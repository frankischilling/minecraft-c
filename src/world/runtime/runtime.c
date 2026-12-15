#include "../cache/acquire_internal.h"
#include "../storage/generated_internal.h"
#include "../storage/metadata_internal.h"
#include "../storage/objects_internal.h"
#include "activation_entity_execution_internal.h"
#include "activation_internal.h"
#include "activation_tile_execution_internal.h"
#include "chunk_provider_internal.h"
#include "construction_internal.h"
#include "execution_children_internal.h"
#include "generation/generation_internal.h"
#include "loading/loading_internal.h"
#include "mc/world/runtime/maintenance.h"
#include "mc/world/runtime/population/overworld.h"
#include "mc/world/storage/source_chunk_loader.h"
#include "mc/world/storage/source_handler.h"
#include "millis.h"
#include "runtime_execution_internal.h"
#include "runtime_internal.h"
#include "saving/player_metadata_internal.h"
#include "saving/progress_internal.h"
#include "saving/saving_internal.h"

#include <stdlib.h>

/* Native stack descriptor: the public coordinator remains its first member.
 * All actual opaque World/loader/provider owner identities remain unchanged.
 * Only our two explicit owned thunks recover this typed enclosing descriptor;
 * no permanent World execution field, global observer or TLS is introduced. */
typedef struct mc_runtime_execution_context {
    mc_chunk_acquire_context context;
    mc_entity_tick_execution *execution;
    mc_world_runtime_execution_code code;
    mc_world_runtime_execution_result *result;
} mc_runtime_execution_context;

static mc_world_storage_status runtime_error(mc_world_storage_error *error,
                                             mc_world_storage_status status,
                                             const char *operation) {
    if (error != NULL)
        *error = (mc_world_storage_error){status, operation, 0};
    return status;
}

static void acquisition_error_init(mc_world_runtime_acquisition_error *error) {
    static const mc_world_runtime_acquisition_error zero = {.status = MC_CHUNK_ACQUIRE_OK};
    *error = zero;
    mc_live_tile_entities_error_init(&error->tile_entity);
    error->registry = error->tile_entity.registry;
    mc_world_entity_load_error_init(&error->load_entity);
    mc_world_entity_batch_error_init(&error->batch);
}

static void lifecycle_error_init(mc_world_runtime_lifecycle_error *error) {
    static const mc_world_runtime_lifecycle_error zero = {.status = MC_CHUNK_LIFECYCLE_OK};
    *error = zero;
    error->save.entity_slice = SIZE_MAX;
    error->save.entity_index = SIZE_MAX;
    mc_entity_nbt_error_init(&error->save.entity);
    mc_live_tile_entities_error_init(&error->save.tile_entity);
    mc_world_player_metadata_error_init(&error->save.metadata);
    mc_live_tile_entities_error_init(&error->tile_entity);
    mc_world_entity_batch_error_init(&error->batch);
}

static void lifecycle_cause(mc_world_runtime *runtime, mc_world_storage_error cause) {
    if (runtime->lifecycle_error != NULL) {
        lifecycle_error_init(runtime->lifecycle_error);
        runtime->lifecycle_error->cause = cause;
    }
}

static void acquisition_cause(mc_world_runtime *runtime, mc_world_storage_error cause) {
    if (runtime->acquisition_error != NULL) {
        acquisition_error_init(runtime->acquisition_error);
        runtime->acquisition_error->cause = cause;
    }
}

static void acquisition_activation(mc_world_runtime *runtime,
                                   const mc_world_activation_error *error) {
    if (runtime->acquisition_error != NULL) {
        acquisition_cause(runtime, error->cause);
        runtime->acquisition_error->tile_entity = error->tile_entity;
        runtime->acquisition_error->batch = error->batch;
        runtime->acquisition_error->registry = error->tile_entity.registry;
        runtime->acquisition_error->registry_failure = error->tile_entity.registry_failure;
        runtime->acquisition_error->activation_bytecode = error->bytecode;
        runtime->acquisition_error->activation_world_bytecode = error->world_bytecode;
    }
}

static void lifecycle_activation(mc_world_runtime *runtime,
                                 const mc_world_activation_error *error) {
    if (runtime->lifecycle_error != NULL) {
        lifecycle_cause(runtime, error->cause);
        runtime->lifecycle_error->tile_entity = error->tile_entity;
        runtime->lifecycle_error->batch = error->batch;
        runtime->lifecycle_error->activation_bytecode = error->bytecode;
        runtime->lifecycle_error->activation_world_bytecode = error->world_bytecode;
    }
}

static mc_java_random_profile_status random_result(mc_world_runtime *runtime,
                                                   mc_java_random_profile_status status) {
    runtime->last_random_status = status;
    if (status != MC_JAVA_RANDOM_PROFILE_OK) {
        mc_world_storage_status mapped =
            status == MC_JAVA_RANDOM_PROFILE_INVALID_ARGUMENT ? MC_WORLD_STORAGE_INVALID_ARGUMENT
            : status == MC_JAVA_RANDOM_PROFILE_LIMIT          ? MC_WORLD_STORAGE_LIMIT
            : status == MC_JAVA_RANDOM_PROFILE_ALLOCATION_FAILED
                ? MC_WORLD_STORAGE_ALLOCATION_FAILED
                : MC_WORLD_STORAGE_UNSUPPORTED_STATE;
        runtime_error(&runtime->last_error, mapped, "runtime default random");
    }
    return status;
}

static bool reference_retain(void *owner, mc_chunk_state *chunk) {
    mc_world_runtime *runtime = owner;
    if (runtime->local_leases == SIZE_MAX) {
        runtime_error(&runtime->last_error, MC_WORLD_STORAGE_LIMIT, "runtime local lease retain");
        acquisition_cause(runtime, runtime->last_error);
        lifecycle_cause(runtime, runtime->last_error);
        return false;
    }
    if (chunk != &runtime->fallback &&
        mc_world_store_lease_chunk(runtime->options.store, chunk, &runtime->last_error) !=
            MC_WORLD_STORAGE_OK) {
        acquisition_cause(runtime, runtime->last_error);
        lifecycle_cause(runtime, runtime->last_error);
        return false;
    }
    ++runtime->local_leases;
    return true;
}

static void reference_release(void *owner, mc_chunk_state *chunk) {
    mc_world_runtime *runtime = owner;
    if (chunk != &runtime->fallback)
        (void)mc_world_store_release_chunk(runtime->options.store, chunk, NULL);
    --runtime->local_leases;
}

static mc_chunk_load_result load(void *owner, const mc_chunk_acquire_context *context, int32_t x,
                                 int32_t z, mc_chunk_state **out) {
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME) {
        mc_world_game_load_error error;
        mc_world_storage_status status = mc_world_runtime_load_game(runtime, x, z, out, &error);
        runtime->last_error = error.cause;
        if (status != MC_WORLD_STORAGE_OK && status != MC_WORLD_STORAGE_MISSING) {
            acquisition_cause(runtime, runtime->last_error);
            if (runtime->acquisition_error != NULL) {
                runtime->acquisition_error->tile_entity = error.tile_entity;
                runtime->acquisition_error->load_entity = error.entity;
                runtime->acquisition_error->registry = error.tile_entity.registry;
                runtime->acquisition_error->registry_failure = error.tile_entity.registry_failure;
                runtime->acquisition_error->load_bytecode = error.region_bytecode;
                runtime->acquisition_error->load_builder_bytecode = error.builder_bytecode;
                runtime->acquisition_error->source_chunk = error.source_chunk;
                if (error.source_chunk != NULL &&
                    error.source_chunk->registry.status != MC_REGISTRY_OK) {
                    runtime->acquisition_error->registry = error.source_chunk->registry;
                    runtime->acquisition_error->registry_failure = (mc_world_registry_failure){0};
                }
            }
        }
        return status == MC_WORLD_STORAGE_OK        ? MC_CHUNK_LOAD_LOADED
               : status == MC_WORLD_STORAGE_MISSING ? MC_CHUNK_LOAD_MISS
                                                    : MC_CHUNK_LOAD_FATAL;
    }
    mc_chunk_load_result result =
        mc_world_store_load_callback(&runtime->loader, context, x, z, out);
    runtime->last_error = runtime->loader.last_error;
    if (result == MC_CHUNK_LOAD_FATAL)
        acquisition_cause(runtime, runtime->loader.last_error);
    if (result == MC_CHUNK_LOAD_MISS && runtime->options.generator == NULL &&
        runtime->construction.mode == MC_WORLD_RUNTIME_COMPOSITION)
        return MC_CHUNK_LOAD_FATAL;
    return result;
}

static bool generate_game(mc_world_runtime *runtime, mc_chunk_provider *provider, int32_t x,
                          int32_t z, mc_chunk_state **out) {
    mc_world_generation_error error;
    mc_world_storage_status status = mc_chunk_provider_generate_game(provider, x, z, out, &error);
    if (status != MC_WORLD_STORAGE_OK) {
        runtime->last_error = error.cause;
        acquisition_cause(runtime, error.cause);
        if (error.registry.status != MC_REGISTRY_OK)
            runtime->last_registry_error = error.registry;
        if (runtime->acquisition_error != NULL) {
            runtime->acquisition_error->registry = error.registry;
            runtime->acquisition_error->registry_failure = (mc_world_registry_failure){0};
        }
    }
    return status == MC_WORLD_STORAGE_OK;
}

static bool generate(void *owner, const mc_chunk_acquire_context *context, int32_t x, int32_t z,
                     mc_chunk_state **out) {
    (void)context;
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME) {
        return generate_game(runtime, runtime->fields.v, x, z, out);
    }
    mc_world_store_reservation *reservation = NULL;
    if (mc_world_store_reserve_chunk(runtime->options.store, runtime->options.dimension,
                                     &reservation, &runtime->last_error) != MC_WORLD_STORAGE_OK) {
        acquisition_cause(runtime, runtime->last_error);
        return false;
    }
    mc_overworld_chunk *staging = calloc(1, sizeof(*staging));
    uint8_t *blocks = malloc(MC_CHUNK_BLOCKS);
    bool success = false;
    if (staging == NULL || blocks == NULL) {
        runtime_error(&runtime->last_error, MC_WORLD_STORAGE_ALLOCATION_FAILED,
                      "generation staging");
    } else {
        mc_overworld_generator_status status = mc_overworld_generator_generate(
            runtime->options.generator, x, z, runtime->options.generation, staging, blocks,
            MC_CHUNK_BLOCKS);
        if (status == MC_OVERWORLD_GENERATOR_OK) {
            success =
                mc_world_store_retain_reserved(runtime->options.store, reservation, &staging->chunk,
                                               out, &runtime->last_error) == MC_WORLD_STORAGE_OK;
        } else {
            mc_world_storage_status mapped = status == MC_OVERWORLD_GENERATOR_ALLOCATION_FAILED
                                                 ? MC_WORLD_STORAGE_ALLOCATION_FAILED
                                             : status == MC_OVERWORLD_GENERATOR_LIMIT
                                                 ? MC_WORLD_STORAGE_LIMIT
                                             : status == MC_OVERWORLD_GENERATOR_INVALID_ARGUMENT
                                                 ? MC_WORLD_STORAGE_INVALID_ARGUMENT
                                                 : MC_WORLD_STORAGE_UNSUPPORTED_STATE;
            runtime_error(&runtime->last_error, mapped,
                          mc_overworld_generator_status_string(status));
        }
    }
    if (!success) {
        acquisition_cause(runtime, runtime->last_error);
        (void)mc_world_store_cancel_reservation(runtime->options.store, reservation, NULL);
    }
    free(blocks);
    free(staging);
    return success;
}

static bool register_tile_entities_run(void *owner, const mc_chunk_acquire_context *context,
                                       mc_chunk_state *chunk,
                                       const mc_runtime_execution_context *owned) {
    (void)context;
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode != MC_WORLD_RUNTIME_GAME)
        return true;
    mc_world_activation_error error;
    mc_world_runtime_execution_result child;
    mc_world_runtime_execution_result_init(&child);
    mc_world_storage_status status =
        owned == NULL
            ? mc_world_runtime_register_chunk_tile_entities(
                  mc_world_store_chunk_object(runtime->options.store, chunk), &error)
            : mc_world_runtime_register_chunk_tile_entities_in_execution(
                  owned->execution, mc_world_store_chunk_object(runtime->options.store, chunk),
                  owned->code, &error, &child);
    if (status != MC_WORLD_STORAGE_OK) {
        runtime->last_error = error.cause;
        acquisition_activation(runtime, &error);
        if (owned != NULL) {
            const mc_world_storage_status forwarded =
                mc_world_runtime_execution_result_forward(owned->result, &child);
            mc_world_runtime_execution_result_note(owned->result, forwarded,
                                                   "Acquisition actual TileEntity child result",
                                                   owned->code.tile_receiver_site);
        }
    }
    return status == MC_WORLD_STORAGE_OK;
}

static bool register_tile_entities(void *owner, const mc_chunk_acquire_context *context,
                                   mc_chunk_state *chunk) {
    return register_tile_entities_run(owner, context, chunk, NULL);
}

static bool register_tile_entities_owned(void *owner, const mc_chunk_acquire_context *context,
                                         mc_chunk_state *chunk) {
    return register_tile_entities_run(owner, context, chunk,
                                      (const mc_runtime_execution_context *)context);
}

static bool register_entities_run(void *owner, const mc_chunk_acquire_context *context,
                                  mc_chunk_state *chunk, size_t slice,
                                  const mc_runtime_execution_context *owned) {
    (void)context;
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode != MC_WORLD_RUNTIME_GAME)
        return true;
    mc_world_activation_error error;
    mc_world_runtime_execution_result child;
    mc_world_runtime_execution_result_init(&child);
    mc_world_storage_status status =
        owned == NULL
            ? mc_world_runtime_register_chunk_entities(
                  mc_world_store_chunk_object(runtime->options.store, chunk), slice, &error)
            : mc_world_runtime_register_chunk_entities_detailed_in_execution(
                  owned->execution, mc_world_store_chunk_object(runtime->options.store, chunk),
                  slice, owned->code, &error, &child);
    if (status != MC_WORLD_STORAGE_OK) {
        runtime->last_error = error.cause;
        acquisition_activation(runtime, &error);
        if (owned != NULL) {
            const mc_world_storage_status forwarded =
                mc_world_runtime_execution_result_forward(owned->result, &child);
            mc_world_runtime_execution_result_note(owned->result, forwarded,
                                                   "Acquisition actual Entity child result",
                                                   owned->code.entity_receiver_site);
        }
    }
    return status == MC_WORLD_STORAGE_OK;
}

static bool register_entities(void *owner, const mc_chunk_acquire_context *context,
                              mc_chunk_state *chunk, size_t slice) {
    return register_entities_run(owner, context, chunk, slice, NULL);
}

static bool register_entities_owned(void *owner, const mc_chunk_acquire_context *context,
                                    mc_chunk_state *chunk, size_t slice) {
    return register_entities_run(owner, context, chunk, slice,
                                 (const mc_runtime_execution_context *)context);
}

static bool populate_game(mc_world_runtime *runtime, mc_chunk_provider *provider, int32_t x,
                          int32_t z) {
    mc_world_overworld_population_error error;
    const mc_world_storage_status status = mc_chunk_provider_populate_game(provider, x, z, &error);
    if (status != MC_WORLD_STORAGE_OK) {
        runtime->last_error = error.cause;
        acquisition_cause(runtime, error.cause);
        if (runtime->acquisition_error != NULL) {
            runtime->acquisition_error->registry = error.registry;
            runtime->acquisition_error->registry_failure = (mc_world_registry_failure){0};
            runtime->acquisition_error->population =
                mc_world_overworld_population_context_get(&error);
        }
    }
    return status == MC_WORLD_STORAGE_OK;
}

static bool populate(void *owner, const mc_chunk_acquire_context *context, int32_t x, int32_t z) {
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME) {
        return populate_game(runtime, runtime->fields.v, x, z);
    }
    return runtime->options.populate(runtime->options.provider, context, x, z);
}

static bool captured_generate(void *owner, const mc_chunk_acquire_context *context, int32_t x,
                              int32_t z, mc_chunk_state **out) {
    return generate_game(context->world, owner, x, z, out);
}

static bool captured_populate(void *owner, const mc_chunk_acquire_context *context, int32_t x,
                              int32_t z) {
    return populate_game(context->world, owner, x, z);
}

static mc_chunk_callback_result save_main(void *owner, const mc_chunk_lifecycle_context *context,
                                          mc_chunk_state *chunk) {
    mc_world_runtime *runtime = owner;
    uint32_t growth = 0;
    uint32_t timestamp = 0;
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME) {
        if (!mc_world_store_is_source(runtime->fields.w)) {
            int64_t millis;
            if (mc_platform_current_time_millis(&millis) != MC_PLATFORM_MILLIS_OK) {
                runtime_error(&runtime->last_error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                              "World region wall clock");
                lifecycle_cause(runtime, runtime->last_error);
                return MC_CHUNK_CALLBACK_FATAL;
            }
            timestamp = (uint32_t)(millis / INT64_C(1000));
        }
        mc_world_game_save_error frame;
        const mc_world_storage_status status =
            mc_world_runtime_write_game_chunk(runtime, chunk, timestamp, &growth, &frame);
        runtime->last_error = frame.cause;
        if (status != MC_WORLD_STORAGE_OK && runtime->lifecycle_error != NULL) {
            lifecycle_cause(runtime, frame.cause);
            runtime->lifecycle_error->save = frame;
        }
        return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
    } else {
        timestamp = runtime->options.region_timestamp(runtime->options.clock);
    }
    mc_world_storage_status status =
        runtime->fields.x == NULL
            ? mc_world_store_write_runtime_chunk(runtime->options.store, chunk,
                                                 *context->world_time, timestamp, &growth,
                                                 &runtime->last_error)
            : mc_world_store_write_runtime_chunk_for_info(runtime->options.store, chunk,
                                                          runtime->fields.x, *context->world_time,
                                                          timestamp, &growth, &runtime->last_error);
    if (status != MC_WORLD_STORAGE_OK)
        lifecycle_cause(runtime, runtime->last_error);
    return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
}

static mc_chunk_callback_result save_extra(void *owner, const mc_chunk_lifecycle_context *context,
                                           mc_chunk_state *chunk) {
    (void)owner;
    (void)context;
    (void)chunk;
    return MC_CHUNK_CALLBACK_OK;
}

static mc_chunk_callback_result loader_noop(void *owner,
                                            const mc_chunk_lifecycle_context *context) {
    (void)owner;
    (void)context;
    return MC_CHUNK_CALLBACK_OK;
}

static mc_chunk_callback_result invalidate_tile_entities(void *owner,
                                                         const mc_chunk_lifecycle_context *context,
                                                         mc_chunk_state *chunk) {
    (void)context;
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode != MC_WORLD_RUNTIME_GAME)
        return MC_CHUNK_CALLBACK_OK;
    mc_world_activation_error error;
    mc_world_storage_status status = mc_world_runtime_invalidate_chunk_tile_entities(
        mc_world_store_chunk_object(runtime->options.store, chunk), &error);
    if (status != MC_WORLD_STORAGE_OK) {
        runtime->last_error = error.cause;
        lifecycle_activation(runtime, &error);
    }
    return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
}

static mc_chunk_callback_result defer_entities(void *owner,
                                               const mc_chunk_lifecycle_context *context,
                                               mc_chunk_state *chunk, size_t slice) {
    (void)context;
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode != MC_WORLD_RUNTIME_GAME)
        return MC_CHUNK_CALLBACK_OK;
    mc_world_activation_error error;
    mc_world_storage_status status = mc_world_runtime_defer_chunk_entities(
        mc_world_store_chunk_object(runtime->options.store, chunk), slice, &error);
    if (status != MC_WORLD_STORAGE_OK) {
        runtime->last_error = error.cause;
        lifecycle_activation(runtime, &error);
    }
    return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
}

static mc_chunk_callback_result
provider_maintenance(void *owner, const mc_chunk_lifecycle_context *context, bool *result) {
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME) {
        const mc_world_storage_status status =
            mc_chunk_provider_maintenance(runtime->fields.v, result, &runtime->last_error);
        if (status != MC_WORLD_STORAGE_OK)
            lifecycle_cause(runtime, runtime->last_error);
        return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
    }
    return runtime->options.provider_maintenance(runtime->options.provider, context, result);
}

static mc_chunk_callback_result session(void *owner, const mc_world_save_context *context) {
    (void)context;
    mc_world_runtime *runtime = owner;
    mc_world_storage_status status;
    mc_world_source_error source = {0};
    const bool source_call = mc_world_store_is_source(runtime->options.store);
    if (source_call) {
        mc_world_source_status child =
            mc_world_store_source_check_session(runtime->options.store, &source);
        status = child == MC_WORLD_SOURCE_OK           ? MC_WORLD_STORAGE_OK
                 : child == MC_WORLD_SOURCE_BUSY       ? MC_WORLD_STORAGE_BUSY
                 : child == MC_WORLD_SOURCE_LIMIT      ? MC_WORLD_STORAGE_LIMIT
                 : child == MC_WORLD_SOURCE_ALLOCATION ? MC_WORLD_STORAGE_ALLOCATION_FAILED
                 : child == MC_WORLD_SOURCE_FILE       ? MC_WORLD_STORAGE_IO_ERROR
                                                       : MC_WORLD_STORAGE_UNSUPPORTED_STATE;
        runtime_error(&runtime->last_error, status, source.operation);
    } else
        status = mc_world_store_check_session(runtime->options.store, &runtime->last_error);
    if (status != MC_WORLD_STORAGE_OK) {
        lifecycle_cause(runtime, runtime->last_error);
        if (source_call && runtime->lifecycle_error != NULL)
            runtime->lifecycle_error->source_session = source;
    }
    return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
}

static mc_chunk_callback_result metadata(void *owner, const mc_world_save_context *context) {
    (void)context;
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME) {
        /* Capture the active private attempt, not a caller result or another
         * World's ambient diagnostics. Synchronous nested saves own/restore
         * their own frames; this local result remains this callback's cause. */
        mc_world_runtime_lifecycle_error *attempt = runtime->lifecycle_error;
        mc_world_info *info = runtime->fields.x;
        mc_world_info_record *record = NULL;
        mc_world_player_metadata_error detail;
        mc_world_storage_error cause = {0};
        mc_world_storage_status status =
            mc_world_runtime_build_player_metadata(runtime, &record, &detail);
        if (status == MC_WORLD_STORAGE_OK && mc_world_store_is_source(runtime->fields.w)) {
            const mc_world_source_status written = mc_world_store_source_write_info_record(
                runtime->fields.w, record, &detail.source_handler);
            status = written == MC_WORLD_SOURCE_OK           ? MC_WORLD_STORAGE_OK
                     : written == MC_WORLD_SOURCE_BUSY       ? MC_WORLD_STORAGE_BUSY
                     : written == MC_WORLD_SOURCE_LIMIT      ? MC_WORLD_STORAGE_LIMIT
                     : written == MC_WORLD_SOURCE_ALLOCATION ? MC_WORLD_STORAGE_ALLOCATION_FAILED
                     : written == MC_WORLD_SOURCE_FILE || written == MC_WORLD_SOURCE_OUTPUT
                         ? MC_WORLD_STORAGE_IO_ERROR
                         : MC_WORLD_STORAGE_UNSUPPORTED_STATE;
            cause = (mc_world_storage_error){status, detail.source_handler.operation, 0};
            if (written != MC_WORLD_SOURCE_OK) {
                detail.status = status;
                detail.operation = detail.source_handler.operation;
            }
        } else if (status == MC_WORLD_STORAGE_OK)
            status = mc_world_store_write_info_record(runtime->fields.w, info, record, &cause);
        else
            cause = (mc_world_storage_error){status, detail.operation, 0};
        mc_world_info_record_release(record);
        runtime->last_error = cause;
        if (status != MC_WORLD_STORAGE_OK && attempt != NULL) {
            lifecycle_error_init(attempt);
            attempt->cause = cause;
            attempt->save.metadata = detail;
        }
        return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
    }
    if (runtime->fields.x != NULL) {
        runtime_error(&runtime->last_error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "live-player metadata serialization");
        lifecycle_cause(runtime, runtime->last_error);
        return MC_CHUNK_CALLBACK_FATAL;
    }
    int64_t timestamp = runtime->options.metadata_timestamp(runtime->options.clock);
    mc_level_info info;
    if (mc_world_runtime_read_info(runtime, &info, &runtime->last_error) != MC_WORLD_STORAGE_OK) {
        lifecycle_cause(runtime, runtime->last_error);
        return MC_CHUNK_CALLBACK_FATAL;
    }
    const mc_world_storage_status status =
        mc_world_store_save_info(runtime->options.store, &info, timestamp, &runtime->last_error);
    if (status != MC_WORLD_STORAGE_OK)
        lifecycle_cause(runtime, runtime->last_error);
    return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
}

static mc_chunk_callback_result auxiliary(void *owner, const mc_world_save_context *context) {
    mc_world_runtime *runtime = owner;
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME) {
        const mc_world_storage_status status =
            mc_world_saved_data_save(runtime->fields.z, &runtime->last_error);
        if (status != MC_WORLD_STORAGE_OK)
            lifecycle_cause(runtime, runtime->last_error);
        return status == MC_WORLD_STORAGE_OK ? MC_CHUNK_CALLBACK_OK : MC_CHUNK_CALLBACK_FATAL;
    }
    return runtime->options.save_auxiliary(runtime->options.auxiliary, context);
}

/* GAME descriptors remain bound to their constructed cache even when a Source
 * callback changes World.v. Composition's provider is an arbitrary borrowed
 * callback owner and must never be interpreted as a concrete provider. */
static mc_chunk_provider *context_cache_owner(const mc_world_runtime *runtime,
                                              const mc_chunk_cache *cache) {
    if (runtime == NULL || runtime->construction.mode != MC_WORLD_RUNTIME_GAME ||
        !runtime->construction.contexts_bound)
        return NULL;
    mc_chunk_provider *provider = runtime->options.provider;
    return mc_chunk_provider_owns_cache(provider, runtime, cache) ? provider : NULL;
}

static void export_cache_bindings(const mc_world_runtime *runtime, const mc_chunk_cache *cache) {
    mc_chunk_provider *owner = context_cache_owner(runtime, cache);
    mc_chunk_provider_cache_export(owner);
    /* Preserve the current receiver's existing conservative raw-export rule,
     * but invalidate the actual escaping descriptor's owner too. */
    if (runtime->fields.v != owner)
        mc_chunk_provider_cache_export(runtime->fields.v);
}

static mc_chunk_callback_result progress(void *owner, const mc_world_save_context *context,
                                         mc_world_save_stage stage) {
    mc_world_runtime *runtime = owner;
    export_cache_bindings(
        runtime, context == NULL || context->chunks == NULL ? NULL : context->chunks->cache);
    return runtime->options.report_progress(runtime->options.progress, context, stage);
}

mc_world_storage_status mc_world_runtime_bind_contexts(mc_world_runtime *runtime,
                                                       mc_world_storage_error *error) {
    if (runtime == NULL || runtime->construction.contexts_bound ||
        runtime->construction.cache_registered ||
        (runtime->construction.mode != MC_WORLD_RUNTIME_COMPOSITION &&
         runtime->construction.mode != MC_WORLD_RUNTIME_GAME))
        return runtime_error(error, MC_WORLD_STORAGE_INVALID_ARGUMENT, "runtime context binding");
    const mc_world_runtime_options *options = &runtime->options;
    bool game = runtime->construction.mode == MC_WORLD_RUNTIME_GAME;
    if (options->store == NULL || (options->dimension != 0 && options->dimension != -1) ||
        (options->policy != MC_CHUNK_ACQUIRE_BASE &&
         options->policy != MC_CHUNK_ACQUIRE_DEDICATED) ||
        (!game && (options->region_timestamp == NULL ||
                   (runtime->fields.x == NULL && options->metadata_timestamp == NULL) ||
                   options->provider_maintenance == NULL || options->save_auxiliary == NULL ||
                   (options->generator == NULL) != (options->generation == NULL) ||
                   (options->generator == NULL) != (options->populate == NULL))) ||
        (game &&
         (runtime->fields.v == NULL || options->generator == NULL || runtime->fields.x == NULL)) ||
        runtime->live.time == NULL || runtime->live.spawn_x == NULL ||
        runtime->live.spawn_y == NULL || runtime->live.spawn_z == NULL ||
        runtime->live.world_force_load == NULL || runtime->live.provider_force_load == NULL ||
        runtime->live.saving_disabled == NULL)
        return runtime_error(error, MC_WORLD_STORAGE_INVALID_ARGUMENT, "runtime context binding");
    if (runtime->construction.mode == MC_WORLD_RUNTIME_COMPOSITION)
        runtime->fallback = (mc_chunk_state){.blank = true, .never_save = true};
    runtime->references = (mc_chunk_references){runtime, reference_retain, reference_release};
    if (!game)
        runtime->loader =
            (mc_world_store_loader){.store = options->store, .dimension = options->dimension};
    else if (runtime->loader.store != options->store ||
             runtime->loader.dimension != options->dimension)
        return runtime_error(error, MC_WORLD_STORAGE_INVALID_ARGUMENT, "World loader binding");
    runtime->acquisition =
        (mc_chunk_acquire_context){.cache = options->cache,
                                   .pending = options->pending,
                                   .fallback = &runtime->fallback,
                                   .world_time = runtime->live.time,
                                   .world_force_load = runtime->live.world_force_load,
                                   .provider_force_load = runtime->live.provider_force_load,
                                   .spawn_x = runtime->live.spawn_x,
                                   .spawn_z = runtime->live.spawn_z,
                                   .policy = options->policy,
                                   .world = runtime,
                                   .loader = runtime,
                                   .provider = runtime,
                                   .load = load,
                                   .generate = game || options->generator != NULL ? generate : NULL,
                                   .register_tile_entities = register_tile_entities,
                                   .register_entities = register_entities,
                                   .populate = game || options->generator != NULL ? populate : NULL,
                                   .references = &runtime->references};
    runtime->lifecycle =
        (mc_chunk_lifecycle_context){.cache = options->cache,
                                     .pending = options->pending,
                                     .world_time = runtime->live.time,
                                     .saving_disabled = runtime->live.saving_disabled,
                                     .policy = options->policy,
                                     .world = runtime,
                                     .loader = runtime,
                                     .provider = runtime,
                                     .save_main = save_main,
                                     .save_extra = save_extra,
                                     .flush = loader_noop,
                                     .loader_maintenance = loader_noop,
                                     .invalidate_tile_entities = invalidate_tile_entities,
                                     .defer_entities = defer_entities,
                                     .provider_maintenance = provider_maintenance,
                                     .references = &runtime->references};
    runtime->saving = (mc_world_save_context){
        .chunks = &runtime->lifecycle,
        .world = runtime,
        .progress = runtime,
        .check_session = session,
        .save_metadata = metadata,
        .save_auxiliary = auxiliary,
        .report_progress = options->report_progress == NULL ? NULL : progress};
    if (!mc_chunk_acquire_validate(&runtime->acquisition) ||
        !mc_world_save_validate(&runtime->saving))
        return runtime_error(error, MC_WORLD_STORAGE_INVALID_ARGUMENT, "runtime context binding");
    mc_world_storage_status status = mc_world_store_register_cache(
        options->store, options->cache, &runtime->acquisition.fallback, error);
    if (status != MC_WORLD_STORAGE_OK)
        return status;
    runtime->construction.cache_registered = true;
    runtime->construction.contexts_bound = true;
    return runtime_error(error, MC_WORLD_STORAGE_OK, NULL);
}

mc_world_storage_status mc_world_runtime_create(const mc_world_runtime_options *options,
                                                mc_world_runtime **out,
                                                mc_world_storage_error *error) {
    if (options == NULL || out == NULL || options->store == NULL ||
        !mc_chunk_cache_validate(options->cache) || !mc_chunk_pending_validate(options->pending) ||
        options->cache->count != 0 || options->cache->insertion_count != 0 ||
        options->pending->count != 0 || options->pending->history == NULL ||
        (options->dimension != 0 && options->dimension != -1) ||
        (options->policy != MC_CHUNK_ACQUIRE_BASE &&
         options->policy != MC_CHUNK_ACQUIRE_DEDICATED) ||
        options->region_timestamp == NULL ||
        (options->world_info == NULL && options->metadata_timestamp == NULL) ||
        options->provider_maintenance == NULL || options->save_auxiliary == NULL ||
        (options->generator == NULL) != (options->generation == NULL) ||
        (options->generator == NULL) != (options->populate == NULL))
        return runtime_error(error, MC_WORLD_STORAGE_INVALID_ARGUMENT, "runtime arguments");
    const mc_level_info *info = mc_world_store_info(options->store);
    const mc_world_info_live *cells = NULL;
    mc_world_info_fields fields;
    int64_t seed;
    if (options->world_info != NULL) {
        cells = mc_world_info_live_get(options->world_info);
        if (cells == NULL ||
            mc_world_info_fields_get(options->world_info, &fields) != MC_WORLD_INFO_OK)
            return runtime_error(error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                 "runtime requires READY WorldInfo");
        seed = fields.value.seed;
    } else if (info == NULL) {
        return runtime_error(error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                             "runtime requires metadata");
    } else {
        seed = info->seed;
    }
    if (options->generator != NULL &&
        (options->dimension != 0 || !options->generator->initialized ||
         options->generator->world_seed != seed || options->generation->lighting == NULL ||
         options->generation->lighting->cache != options->cache))
        return runtime_error(error, MC_WORLD_STORAGE_INVALID_ARGUMENT,
                             "runtime generation binding");
    mc_world_runtime *runtime = calloc(1, sizeof(*runtime));
    if (runtime == NULL)
        return runtime_error(error, MC_WORLD_STORAGE_ALLOCATION_FAILED, "runtime owner");
    if (options->world_info != NULL) {
        mc_world_info_status retained = mc_world_info_retain(options->world_info);
        if (retained != MC_WORLD_INFO_OK) {
            free(runtime);
            return runtime_error(error, MC_WORLD_STORAGE_LIMIT, "runtime WorldInfo hold");
        }
    }
    runtime->options = *options;
    runtime->fields.x = options->world_info;
    runtime->last_random_status = MC_JAVA_RANDOM_PROFILE_OK;
    if (cells == NULL) {
        runtime->legacy_info.time = info->time;
        runtime->legacy_info.spawn_x = info->spawn_x;
        runtime->legacy_info.spawn_y = info->spawn_y;
        runtime->legacy_info.spawn_z = info->spawn_z;
    }
    runtime->live = (mc_world_runtime_state){
        .time = cells == NULL ? &runtime->legacy_info.time : cells->time,
        .spawn_x = cells == NULL ? &runtime->legacy_info.spawn_x : cells->spawn_x,
        .spawn_y = cells == NULL ? &runtime->legacy_info.spawn_y : cells->spawn_y,
        .spawn_z = cells == NULL ? &runtime->legacy_info.spawn_z : cells->spawn_z,
        .world_force_load = &runtime->fields.y,
        .provider_force_load = &runtime->provider_force_load,
        .saving_disabled = &runtime->saving_disabled};
    mc_world_storage_status status = mc_world_runtime_bind_contexts(runtime, error);
    if (status != MC_WORLD_STORAGE_OK) {
        mc_world_info_release(runtime->options.world_info);
        free(runtime);
        return status;
    }
    *out = runtime;
    runtime->construction.mode = MC_WORLD_RUNTIME_COMPOSITION;
    runtime->construction.phase = MC_WORLD_RUNTIME_READY;
    runtime->construction.direct_allocation_bytes = sizeof(*runtime);
    return runtime_error(error, MC_WORLD_STORAGE_OK, NULL);
}

const mc_world_runtime_state *mc_world_runtime_live(mc_world_runtime *runtime) {
    return runtime == NULL || runtime->live.time == NULL ||
                   runtime->construction.phase == MC_WORLD_RUNTIME_RETIRED
               ? NULL
               : &runtime->live;
}

mc_world_info *mc_world_runtime_info(mc_world_runtime *runtime) {
    return runtime == NULL ? NULL : runtime->fields.x;
}

mc_world_storage_status mc_world_runtime_read_info(const mc_world_runtime *runtime,
                                                   mc_level_info *out,
                                                   mc_world_storage_error *error) {
    if (runtime == NULL || out == NULL)
        return runtime_error(error, MC_WORLD_STORAGE_INVALID_ARGUMENT, "runtime info arguments");
    if (runtime->fields.x != NULL) {
        mc_world_info_fields fields;
        (void)mc_world_info_fields_get(runtime->fields.x, &fields);
        *out = (mc_level_info){.seed = fields.value.seed,
                               .spawn_x = fields.value.spawn_x,
                               .spawn_y = fields.value.spawn_y,
                               .spawn_z = fields.value.spawn_z,
                               .time = fields.value.time,
                               .last_played = fields.value.last_played,
                               .size_on_disk = fields.value.size_on_disk,
                               .level_name = mc_world_info_name_text(fields.name),
                               .version = fields.value.version,
                               .rain_time = fields.value.rain_time,
                               .thunder_time = fields.value.thunder_time,
                               .raining = fields.value.raining,
                               .thundering = fields.value.thundering,
                               .player = mc_world_info_player_root(fields.player),
                               .player_dimension = fields.value.player_dimension};
        return runtime_error(error, MC_WORLD_STORAGE_OK, NULL);
    }
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME)
        return runtime_error(error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                             "World Info has not been constructed");
    const mc_level_info *current = mc_world_store_info(runtime->options.store);
    if (current == NULL)
        return runtime_error(error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                             "runtime metadata is missing");
    mc_level_info snapshot = *current;
    snapshot.time = *runtime->live.time;
    snapshot.spawn_x = *runtime->live.spawn_x;
    snapshot.spawn_y = *runtime->live.spawn_y;
    snapshot.spawn_z = *runtime->live.spawn_z;
    *out = snapshot;
    return runtime_error(error, MC_WORLD_STORAGE_OK, NULL);
}

const mc_chunk_acquire_context *mc_world_runtime_acquisition(const mc_world_runtime *runtime) {
    if (runtime == NULL || !runtime->construction.contexts_bound ||
        runtime->construction.phase == MC_WORLD_RUNTIME_RETIRED)
        return NULL;
    export_cache_bindings(runtime, runtime->acquisition.cache);
    return &runtime->acquisition;
}

const mc_chunk_lifecycle_context *mc_world_runtime_lifecycle(const mc_world_runtime *runtime) {
    if (runtime == NULL || !runtime->construction.contexts_bound ||
        runtime->construction.phase == MC_WORLD_RUNTIME_RETIRED)
        return NULL;
    export_cache_bindings(runtime, runtime->lifecycle.cache);
    return &runtime->lifecycle;
}

const mc_world_save_context *mc_world_runtime_saving(const mc_world_runtime *runtime) {
    if (runtime == NULL || !runtime->construction.contexts_bound ||
        runtime->construction.phase == MC_WORLD_RUNTIME_RETIRED)
        return NULL;
    export_cache_bindings(runtime,
                          runtime->saving.chunks == NULL ? NULL : runtime->saving.chunks->cache);
    return &runtime->saving;
}

const mc_world_storage_error *mc_world_runtime_last_error(const mc_world_runtime *runtime) {
    return runtime == NULL ? NULL : &runtime->last_error;
}

mc_java_random_profile *mc_world_runtime_random_profile(const mc_world_runtime *runtime) {
    return runtime == NULL ? NULL : runtime->options.random_profile;
}

mc_java_random_profile_status mc_world_runtime_construct_default_random(mc_world_runtime *runtime,
                                                                        mc_java_random *out) {
    if (runtime == NULL)
        return MC_JAVA_RANDOM_PROFILE_INVALID_ARGUMENT;
    if (out == NULL || runtime->options.random_profile == NULL ||
        runtime->construction.phase == MC_WORLD_RUNTIME_RETIRED)
        return random_result(runtime, MC_JAVA_RANDOM_PROFILE_INVALID_ARGUMENT);
    if (runtime->active_calls == SIZE_MAX)
        return random_result(runtime, MC_JAVA_RANDOM_PROFILE_LIMIT);
    ++runtime->active_calls;
    mc_java_random_profile_status status =
        mc_java_random_construct_default(runtime->options.random_profile, out);
    --runtime->active_calls;
    return random_result(runtime, status);
}

mc_java_random_profile_status mc_world_runtime_last_random_status(const mc_world_runtime *runtime) {
    return runtime == NULL ? MC_JAVA_RANDOM_PROFILE_INVALID_ARGUMENT : runtime->last_random_status;
}

bool mc_world_runtime_binding_retain(mc_world_runtime *runtime) {
    if (runtime == NULL)
        return false;
    if (runtime->construction.phase == MC_WORLD_RUNTIME_RETIRED) {
        runtime_error(&runtime->last_error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "retired World binding");
        return false;
    }
    if (runtime->persistent_bindings == SIZE_MAX) {
        runtime_error(&runtime->last_error, MC_WORLD_STORAGE_LIMIT, "runtime binding retain");
        return false;
    }
    ++runtime->persistent_bindings;
    return true;
}

void mc_world_runtime_binding_release(mc_world_runtime *runtime) {
    if (runtime == NULL)
        return;
    if (runtime->persistent_bindings == 0) {
        runtime_error(&runtime->last_error, MC_WORLD_STORAGE_INVALID_ARGUMENT,
                      "runtime binding release");
        return;
    }
    --runtime->persistent_bindings;
}

static mc_chunk_acquire_status enter_acquire(mc_world_runtime *runtime,
                                             mc_world_storage_error *cause) {
    if (runtime == NULL) {
        runtime_error(cause, MC_WORLD_STORAGE_INVALID_ARGUMENT, "runtime acquisition owner");
        return MC_CHUNK_ACQUIRE_INVALID_ARGUMENT;
    }
    if (!runtime->construction.contexts_bound ||
        runtime->construction.phase == MC_WORLD_RUNTIME_RETIRED) {
        runtime_error(&runtime->last_error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "runtime acquisition context not installed");
        *cause = runtime->last_error;
        return MC_CHUNK_ACQUIRE_INVALID_ARGUMENT;
    }
    if (runtime->active_calls == SIZE_MAX) {
        runtime_error(cause, MC_WORLD_STORAGE_LIMIT, "runtime acquisition call hold");
        return MC_CHUNK_ACQUIRE_LIMIT;
    }
    ++runtime->active_calls;
    return MC_CHUNK_ACQUIRE_OK;
}

typedef enum acquisition_operation {
    ACQUISITION_ACQUIRE,
    ACQUISITION_GET,
    ACQUISITION_POPULATE,
    ACQUISITION_MARK_DROP
} acquisition_operation;

/* Keep the descendant diagnostic frame off the callback-free owned-hit stack.
 * These are the project's supported compilers; the fallback remains C17. */
#if defined(_MSC_VER)
#define MC_RUNTIME_ACQUISITION_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define MC_RUNTIME_ACQUISITION_NOINLINE __attribute__((noinline))
#else
#define MC_RUNTIME_ACQUISITION_NOINLINE
#endif

/* Preserve the ACTUAL returned outcome before the scoped full frame is
 * restored or a caller projects it. A refused finish leaves its exact ordinary
 * continuation in required caller storage; it owns nothing independently. */
static void execution_returned(mc_entity_tick_execution *execution,
                               mc_world_runtime_execution_result *result,
                               const mc_entity_tick_execution_loader_attempt *attempt,
                               mc_chunk_acquire_status actual,
                               const mc_world_runtime_acquisition_error *frame) {
    const bool child_ready = result->selection_ready;
    const bool child_pending = result->root_pending;
    const mc_entity_tick_execution_loader_selection child = result->selection;
    const mc_entity_tick_execution_loader_attempt child_attempt = result->root_attempt;
    mc_world_runtime_execution_pending *pending = &result->pending[attempt->slot];
    /* This slot was reserved BEFORE any reached child, so a genuine child can
     * occupy only another loader slot. Never overwrite a returned child. */
    if (pending->used) {
        mc_world_runtime_execution_result_note(result, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                               "Acquisition returned attempt slot collision",
                                               execution->site);
        return;
    }
    *pending = (mc_world_runtime_execution_pending){
        .used = true,
        .outcome_valid =
            actual == MC_CHUNK_ACQUIRE_OK || (frame != NULL && frame->status == actual),
        .attempt = *attempt,
        .actual_status = actual,
        .direct_failure = actual == MC_CHUNK_ACQUIRE_OK || child_ready || child_pending
                              ? NULL
                              : (frame == NULL ? NULL : frame->source_chunk),
        .child_ready = child_ready,
        .child_pending = child_pending,
        .child = child,
        .child_attempt = child_attempt};
    result->root_pending = true;
    result->root_attempt = *attempt;
    result->selection_ready = false;
    (void)mc_world_runtime_execution_finish_pending(execution, result);
}

static MC_RUNTIME_ACQUISITION_NOINLINE mc_chunk_acquire_status acquire_entered(
    mc_world_runtime *runtime, int32_t x, int32_t z, mc_chunk_state **out,
    acquisition_operation operation, mc_world_runtime_acquisition_error *error, bool clear_success,
    mc_world_storage_error *failure_cause, mc_world_query_acquisition_failure *query_failure,
    const mc_chunk_acquire_context *context, mc_entity_tick_execution *execution,
    mc_world_runtime_execution_code code, mc_world_runtime_execution_result *result,
    const mc_entity_tick_execution_loader_attempt *attempt,
    const mc_world_acquisition_failure_projection *projection) {
    mc_runtime_execution_context owned;
    if (execution != NULL) {
        owned = (mc_runtime_execution_context){*context, execution, code, result};
        owned.context.register_tile_entities = register_tile_entities_owned;
        owned.context.register_entities = register_entities_owned;
        context = &owned.context;
    }
    mc_world_runtime_acquisition_error frame;
    acquisition_error_init(&frame);
    mc_world_runtime_acquisition_error *previous = runtime->acquisition_error;
    mc_world_runtime_lifecycle_error *previous_lifecycle = runtime->lifecycle_error;
    runtime->acquisition_error = &frame;
    runtime->lifecycle_error = NULL;
    mc_chunk_provider *scope_owner = context_cache_owner(runtime, context->cache);
    mc_chunk_provider_cache_mutation_begin(scope_owner);
    switch (operation) {
        case ACQUISITION_ACQUIRE:
            frame.status = mc_chunk_acquire(context, x, z, out);
            break;
        case ACQUISITION_GET:
            frame.status = mc_chunk_acquire_get(context, x, z, out);
            break;
        case ACQUISITION_POPULATE:
            frame.status = mc_chunk_acquire_populate(context, x, z);
            break;
        case ACQUISITION_MARK_DROP:
            frame.status = mc_chunk_acquire_mark_drop(context, x, z);
            break;
    }
    mc_chunk_provider_cache_mutation_end(scope_owner);
    if (execution != NULL)
        execution_returned(execution, result, attempt, frame.status, &frame);
    runtime->acquisition_error = previous;
    runtime->lifecycle_error = previous_lifecycle;
    --runtime->active_calls;
    if (frame.status != MC_CHUNK_ACQUIRE_OK) {
        if (failure_cause != NULL)
            *failure_cause = frame.cause;
        if (query_failure != NULL)
            *query_failure = mc_world_query_acquisition_failure_of(&frame);
        if (projection != NULL)
            projection->write(runtime, &frame, projection->out);
    }
    if (error != NULL) {
        if (frame.status == MC_CHUNK_ACQUIRE_OK) {
            if (clear_success)
                acquisition_error_init(error);
        } else
            *error = frame;
    }
    return frame.status;
}

/* Both projections of a callback-free failure start with the canonical
 * unreached diagnostic. Reserve it only when a failure reached this path. */
static MC_RUNTIME_ACQUISITION_NOINLINE void acquisition_unreached(
    mc_entity_tick_execution *execution, mc_world_runtime_execution_result *result,
    const mc_entity_tick_execution_loader_attempt *attempt, mc_chunk_acquire_status status,
    const mc_world_storage_error *cause, mc_world_query_acquisition_failure *query_failure,
    mc_world_runtime *runtime, const mc_world_acquisition_failure_projection *projection) {
    mc_world_runtime_acquisition_error frame;
    acquisition_error_init(&frame);
    frame.status = status;
    frame.cause = *cause;
    if (execution != NULL)
        execution_returned(execution, result, attempt, status, &frame);
    if (query_failure != NULL)
        *query_failure = mc_world_query_acquisition_failure_of(&frame);
    if (projection != NULL)
        projection->write(runtime, &frame, projection->out);
}

#undef MC_RUNTIME_ACQUISITION_NOINLINE

static inline bool get_without_callbacks(mc_world_runtime *runtime, int32_t x, int32_t z,
                                         mc_chunk_state **out, bool ordinary,
                                         acquisition_operation *operation,
                                         mc_chunk_acquire_status *status) {
    mc_chunk_provider *provider = runtime->fields.v;
    bool completed =
        mc_chunk_provider_cache_get(provider, &runtime->acquisition, x, z, out, status);
    /* A live generic provider has no index mutation scope to rebuild.
     * Validate it just as GET would, before reserving a diagnostic for
     * callbacks. Only a miss that needs loading enters acquisition. */
    if (!completed && ordinary && provider != NULL && provider->owned_cache == NULL &&
        provider == context_cache_owner(runtime, runtime->acquisition.cache)) {
        completed = mc_chunk_acquire_get_without_loading(&runtime->acquisition, x, z, out, status);
        if (!completed)
            *operation = ACQUISITION_ACQUIRE;
    }
    return completed;
}

static mc_chunk_acquire_status
acquire_attempt(mc_world_runtime *runtime, int32_t x, int32_t z, mc_chunk_state **out,
                acquisition_operation operation, mc_world_runtime_acquisition_error *error,
                bool clear_success, mc_world_storage_error *failure_cause,
                mc_world_query_acquisition_failure *query_failure,
                mc_entity_tick_execution *execution, mc_world_runtime_execution_code code,
                mc_world_runtime_execution_result *result) {
    mc_entity_tick_execution_loader_attempt attempt;
    if (execution != NULL) {
        mc_world_access_failure_lease *unused = NULL;
        mc_world_storage_status owner_status =
            mc_world_execution_child_lease(execution, runtime, &unused);
        if (owner_status == MC_WORLD_STORAGE_OK)
            owner_status = mc_world_execution_acquisition_before(execution, runtime, &attempt);
        if (owner_status != MC_WORLD_STORAGE_OK) {
            mc_world_runtime_execution_result_note(result, owner_status,
                                                   "Acquisition exact evaluated owner admission",
                                                   execution->site);
            if (error != NULL) {
                acquisition_error_init(error);
                error->status = MC_CHUNK_ACQUIRE_STATE_ERROR;
                error->cause = (mc_world_storage_error){
                    owner_status, "Acquisition exact evaluated owner admission", 0};
            }
            return MC_CHUNK_ACQUIRE_STATE_ERROR;
        }
    }
    mc_world_storage_error cause = {0};
    mc_chunk_acquire_status status = enter_acquire(runtime, &cause);
    if (status == MC_CHUNK_ACQUIRE_OK) {
        bool completed = false;
        if (operation == ACQUISITION_GET) {
            completed =
                get_without_callbacks(runtime, x, z, out, execution == NULL, &operation, &status);
        }
        if (!completed)
            return acquire_entered(runtime, x, z, out, operation, error, clear_success,
                                   failure_cause, query_failure, &runtime->acquisition, execution,
                                   code, result, execution == NULL ? NULL : &attempt, NULL);
        --runtime->active_calls;
    }
    if (status != MC_CHUNK_ACQUIRE_OK) {
        if (execution != NULL || query_failure != NULL)
            acquisition_unreached(execution, result, execution == NULL ? NULL : &attempt, status,
                                  &cause, query_failure, runtime, NULL);
        if (failure_cause != NULL)
            *failure_cause = cause;
    } else if (execution != NULL)
        execution_returned(execution, result, &attempt, status, NULL);
    if (error != NULL && (clear_success || status != MC_CHUNK_ACQUIRE_OK)) {
        acquisition_error_init(error);
        error->status = status;
        error->cause = cause;
    }
    return status;
}

mc_chunk_acquire_status
mc_world_runtime_acquire_captured_provider(mc_chunk_provider *provider, int32_t x, int32_t z,
                                           mc_chunk_state **out,
                                           mc_world_runtime_acquisition_error *error) {
    mc_world_runtime *runtime = NULL;
    mc_world_storage_error cause = {0};
    mc_chunk_acquire_status status = MC_CHUNK_ACQUIRE_STATE_ERROR;
    if (mc_chunk_provider_acquire_owner(provider, &runtime, &cause) != MC_WORLD_STORAGE_OK)
        goto refused;
    if (runtime->construction.mode != MC_WORLD_RUNTIME_GAME || runtime->classes == NULL ||
        runtime->classes->side != MC_WORLD_INFO_CLIENT ||
        runtime->acquisition.cache != &provider->cache ||
        runtime->acquisition.pending != &provider->pending) {
        runtime_error(&cause, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "Captured provider actual client acquisition context");
        goto refused;
    }
    status = enter_acquire(runtime, &cause);
    if (status == MC_CHUNK_ACQUIRE_OK) {
        /* Native value-only call context: actual owning storage and all other
         * callbacks stay shared. Only the captured provider's own virtual
         * generation/population receiver differs from a current-World read. */
        mc_chunk_acquire_context context = runtime->acquisition;
        context.provider = provider;
        if (context.generate != NULL)
            context.generate = captured_generate;
        if (context.populate != NULL)
            context.populate = captured_populate;
        return acquire_entered(runtime, x, z, out, ACQUISITION_ACQUIRE, error, true, NULL, NULL,
                               &context, NULL, (mc_world_runtime_execution_code){0}, NULL, NULL,
                               NULL);
    }
refused:
    if (error != NULL) {
        acquisition_error_init(error);
        error->status = status;
        error->cause = cause;
    }
    return status;
}

mc_chunk_acquire_status mc_world_runtime_acquire(mc_world_runtime *runtime, int32_t x, int32_t z,
                                                 mc_chunk_state **out) {
    const mc_chunk_acquire_status status =
        acquire_attempt(runtime, x, z, out, ACQUISITION_ACQUIRE, NULL, true, NULL, NULL, NULL,
                        (mc_world_runtime_execution_code){0}, NULL);
    if (status == MC_CHUNK_ACQUIRE_OK)
        export_cache_bindings(runtime, runtime->acquisition.cache);
    return status;
}

mc_chunk_acquire_status mc_world_runtime_get(mc_world_runtime *runtime, int32_t x, int32_t z,
                                             mc_chunk_state **out) {
    const mc_chunk_acquire_status status = mc_world_runtime_get_detailed(runtime, x, z, out, NULL);
    if (status == MC_CHUNK_ACQUIRE_OK)
        export_cache_bindings(runtime, runtime->acquisition.cache);
    return status;
}

mc_chunk_acquire_status mc_world_runtime_get_detailed(mc_world_runtime *runtime, int32_t x,
                                                      int32_t z, mc_chunk_state **out,
                                                      mc_world_runtime_acquisition_error *error) {
    return acquire_attempt(runtime, x, z, out, ACQUISITION_GET, error, true, NULL, NULL, NULL,
                           (mc_world_runtime_execution_code){0}, NULL);
}

mc_chunk_acquire_status mc_world_runtime_get_failure(mc_world_runtime *runtime, int32_t x,
                                                     int32_t z, mc_chunk_state **out,
                                                     mc_world_runtime_acquisition_error *error) {
    return acquire_attempt(runtime, x, z, out, ACQUISITION_GET, error, false, NULL, NULL, NULL,
                           (mc_world_runtime_execution_code){0}, NULL);
}

mc_chunk_acquire_status mc_world_runtime_get_failure_cause(mc_world_runtime *runtime, int32_t x,
                                                           int32_t z, mc_chunk_state **out,
                                                           mc_world_storage_error *cause) {
    /* A live resident entry needs no callbacks or additional World hold.
     * Misses still enter the ordinary acquiring getter. */
    if (runtime != NULL && runtime->acquisition_error != NULL && runtime->active_calls != 0 &&
        out != NULL && runtime->construction.phase != MC_WORLD_RUNTIME_RETIRED &&
        runtime->acquisition.world == runtime &&
        mc_chunk_provider_cache_resident_get(runtime, x, z, out))
        return MC_CHUNK_ACQUIRE_OK;
    return acquire_attempt(runtime, x, z, out, ACQUISITION_GET, NULL, false, cause, NULL, NULL,
                           (mc_world_runtime_execution_code){0}, NULL);
}

mc_chunk_acquire_status
mc_world_runtime_get_projected_failure(mc_world_runtime *runtime, int32_t x, int32_t z,
                                       mc_chunk_state **out,
                                       const mc_world_acquisition_failure_projection *projection) {
    mc_world_storage_error cause = {0};
    mc_chunk_acquire_status status = enter_acquire(runtime, &cause);
    if (status == MC_CHUNK_ACQUIRE_OK) {
        acquisition_operation operation = ACQUISITION_GET;
        if (!get_without_callbacks(runtime, x, z, out, true, &operation, &status))
            return acquire_entered(runtime, x, z, out, operation, NULL, false, NULL, NULL,
                                   &runtime->acquisition, NULL,
                                   (mc_world_runtime_execution_code){0}, NULL, NULL, projection);
        --runtime->active_calls;
    }
    if (status != MC_CHUNK_ACQUIRE_OK && projection != NULL)
        acquisition_unreached(NULL, NULL, NULL, status, &cause, NULL, runtime, projection);
    return status;
}

mc_chunk_acquire_status
mc_world_runtime_get_query_failure(mc_world_runtime *runtime, int32_t x, int32_t z,
                                   mc_chunk_state **out,
                                   mc_world_query_acquisition_failure *failure) {
    return acquire_attempt(runtime, x, z, out, ACQUISITION_GET, NULL, false, NULL, failure, NULL,
                           (mc_world_runtime_execution_code){0}, NULL);
}

mc_chunk_acquire_status mc_world_runtime_populate(mc_world_runtime *runtime, int32_t x, int32_t z) {
    return acquire_attempt(runtime, x, z, NULL, ACQUISITION_POPULATE, NULL, true, NULL, NULL, NULL,
                           (mc_world_runtime_execution_code){0}, NULL);
}

mc_chunk_acquire_status mc_world_runtime_mark_drop(mc_world_runtime *runtime, int32_t x,
                                                   int32_t z) {
    return acquire_attempt(runtime, x, z, NULL, ACQUISITION_MARK_DROP, NULL, true, NULL, NULL, NULL,
                           (mc_world_runtime_execution_code){0}, NULL);
}

static mc_chunk_acquire_status
acquire_in_execution(mc_entity_tick_execution *execution, mc_world_runtime *runtime,
                     mc_world_runtime_execution_code code, int32_t x, int32_t z,
                     mc_chunk_state **out, mc_world_runtime_acquisition_error *error,
                     mc_world_runtime_execution_result *result, acquisition_operation operation,
                     bool clear_success) {
    mc_world_runtime_execution_result_init(result);
    if (execution == NULL || result == NULL) {
        const mc_entity_tick_execution_site site = {NULL, NULL, NULL, -1};
        mc_world_runtime_execution_result_note(result, MC_WORLD_STORAGE_INVALID_ARGUMENT,
                                               "Acquisition required execution/code/result", site);
        if (error != NULL) {
            acquisition_error_init(error);
            error->status = MC_CHUNK_ACQUIRE_STATE_ERROR;
            error->cause = (mc_world_storage_error){
                MC_WORLD_STORAGE_INVALID_ARGUMENT, "Acquisition required execution/code/result", 0};
        }
        return MC_CHUNK_ACQUIRE_STATE_ERROR;
    }
    return acquire_attempt(runtime, x, z, out, operation, error, clear_success, NULL, NULL,
                           execution, code, result);
}

mc_chunk_acquire_status
mc_world_runtime_get_in_execution(mc_entity_tick_execution *execution, mc_world_runtime *runtime,
                                  mc_world_runtime_execution_code code, int32_t x, int32_t z,
                                  mc_chunk_state **out, mc_world_runtime_acquisition_error *error,
                                  mc_world_runtime_execution_result *result) {
    return acquire_in_execution(execution, runtime, code, x, z, out, error, result, ACQUISITION_GET,
                                true);
}

mc_chunk_acquire_status mc_world_runtime_get_failure_in_execution(
    mc_entity_tick_execution *execution, mc_world_runtime *runtime,
    mc_world_runtime_execution_code code, int32_t x, int32_t z, mc_chunk_state **out,
    mc_world_runtime_acquisition_error *error, mc_world_runtime_execution_result *result) {
    return acquire_in_execution(execution, runtime, code, x, z, out, error, result, ACQUISITION_GET,
                                false);
}

mc_chunk_acquire_status mc_world_runtime_acquire_in_execution(
    mc_entity_tick_execution *execution, mc_world_runtime *runtime,
    mc_world_runtime_execution_code code, int32_t x, int32_t z, mc_chunk_state **out,
    mc_world_runtime_acquisition_error *error, mc_world_runtime_execution_result *result) {
    return acquire_in_execution(execution, runtime, code, x, z, out, error, result,
                                ACQUISITION_ACQUIRE, true);
}

static mc_chunk_lifecycle_status enter_lifecycle(mc_world_runtime *runtime,
                                                 mc_world_storage_error *cause) {
    if (runtime == NULL) {
        runtime_error(cause, MC_WORLD_STORAGE_INVALID_ARGUMENT, "runtime lifecycle owner");
        return MC_CHUNK_LIFECYCLE_INVALID_ARGUMENT;
    }
    if (!runtime->construction.contexts_bound ||
        runtime->construction.phase == MC_WORLD_RUNTIME_RETIRED) {
        runtime_error(&runtime->last_error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "runtime lifecycle context not installed");
        *cause = runtime->last_error;
        return MC_CHUNK_LIFECYCLE_INVALID_ARGUMENT;
    }
    if (runtime->active_calls == SIZE_MAX) {
        runtime_error(cause, MC_WORLD_STORAGE_LIMIT, "runtime lifecycle call hold");
        return MC_CHUNK_LIFECYCLE_LIMIT;
    }
    ++runtime->active_calls;
    return MC_CHUNK_LIFECYCLE_OK;
}

typedef enum lifecycle_operation {
    LIFECYCLE_SAVE_CHUNKS,
    LIFECYCLE_SAVE_WORLD,
    LIFECYCLE_SAVE_CLIENT,
    LIFECYCLE_MAINTAIN,
    LIFECYCLE_FINISH_MAINTENANCE,
    LIFECYCLE_TICK_MAINTENANCE
} lifecycle_operation;

static bool finish_idle_client_maintenance(mc_world_runtime *runtime, mc_chunk_provider *owner,
                                           lifecycle_operation operation) {
    const mc_chunk_lifecycle_context *context = &runtime->lifecycle;
    if ((operation != LIFECYCLE_FINISH_MAINTENANCE && operation != LIFECYCLE_TICK_MAINTENANCE) ||
        owner == NULL || owner != runtime->fields.v ||
        runtime->construction.mode != MC_WORLD_RUNTIME_GAME || runtime->classes == NULL ||
        runtime->classes->side != MC_WORLD_INFO_CLIENT ||
        context->policy != MC_CHUNK_ACQUIRE_BASE || context->pending == NULL ||
        context->pending->count != 0 || context->loader != runtime ||
        context->provider != runtime || context->loader_maintenance != loader_noop ||
        context->provider_maintenance != provider_maintenance)
        return false;
    mc_chunk_provider_fields provider;
    if (mc_chunk_provider_internal_fields(owner, &provider, NULL) != MC_WORLD_STORAGE_OK ||
        provider.pending != context->pending || provider.store != runtime->fields.w ||
        provider.store != runtime->options.store || !mc_chunk_provider_cache_current(owner) ||
        !mc_chunk_lifecycle_validate(context) || context->pending->history == NULL ||
        context->invalidate_tile_entities == NULL || context->defer_entities == NULL)
        return false;
    /* This empty native client pass invokes only the loader no-op and the
     * concrete provider's false return. Neither can change the cache or call
     * back into the World. Its result storage is local to maintenance. */
    bool again;
    (void)loader_noop(context->loader, context);
    (void)provider_maintenance(context->provider, context, &again);
    return true;
}

static mc_chunk_lifecycle_status lifecycle_attempt_progress(mc_world_runtime *runtime, bool force,
                                                            int32_t pass, bool *out,
                                                            lifecycle_operation operation,
                                                            mc_world_runtime_lifecycle_error *error,
                                                            const mc_world_save_context *progress) {
    mc_world_runtime_lifecycle_error frame;
    lifecycle_error_init(&frame);
    frame.status = enter_lifecycle(runtime, &frame.cause);
    if (frame.status == MC_CHUNK_LIFECYCLE_OK) {
        mc_world_runtime_lifecycle_error *previous = runtime->lifecycle_error;
        mc_world_runtime_acquisition_error *previous_acquisition = runtime->acquisition_error;
        runtime->lifecycle_error = &frame;
        runtime->acquisition_error = NULL;
        mc_chunk_provider *scope_owner = context_cache_owner(runtime, runtime->lifecycle.cache);
        if (finish_idle_client_maintenance(runtime, scope_owner, operation))
            goto restore_scope;
        mc_chunk_provider_cache_mutation_begin(scope_owner);
        switch (operation) {
            case LIFECYCLE_SAVE_CHUNKS:
                frame.status = mc_chunk_lifecycle_save(&runtime->lifecycle, force, out);
                break;
            case LIFECYCLE_SAVE_WORLD:
                frame.status =
                    mc_world_lifecycle_save(progress == NULL ? &runtime->saving : progress, force);
                break;
            case LIFECYCLE_SAVE_CLIENT:
                frame.status = mc_world_lifecycle_save_client(&runtime->saving, pass, out);
                break;
            case LIFECYCLE_TICK_MAINTENANCE:
            case LIFECYCLE_MAINTAIN:
                frame.status = mc_chunk_lifecycle_maintain(&runtime->lifecycle, out);
                break;
            case LIFECYCLE_FINISH_MAINTENANCE:
                if (runtime->construction.mode != MC_WORLD_RUNTIME_GAME ||
                    runtime->classes->side != MC_WORLD_INFO_CLIENT ||
                    runtime->lifecycle.policy != MC_CHUNK_ACQUIRE_BASE) {
                    frame.status = MC_CHUNK_LIFECYCLE_STATE_ERROR;
                    runtime_error(&frame.cause, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                  "World.p concrete normal client GAME provider");
                    break;
                }
                /* fd.p reloads the actual provider each pass. The concrete
                 * cache pass runs even with no pending entries; its return is
                 * the actual yf generator result, not pending emptiness. */
                for (;;) {
                    bool again = false;
                    frame.status = mc_chunk_lifecycle_maintain(&runtime->lifecycle, &again);
                    if (frame.status != MC_CHUNK_LIFECYCLE_OK || !again)
                        break;
                }
                break;
        }
        mc_chunk_provider_cache_mutation_end(scope_owner);
    restore_scope:
        runtime->lifecycle_error = previous;
        runtime->acquisition_error = previous_acquisition;
        --runtime->active_calls;
    }
    if (frame.status == MC_CHUNK_LIFECYCLE_OK)
        lifecycle_error_init(&frame);
    else if (frame.cause.status == MC_WORLD_STORAGE_OK) {
        /* Underlying native validation and external callback results need no
         * ambient diagnostic lookup or fabricated TileEntity child. */
        const mc_world_storage_status status =
            frame.status == MC_CHUNK_LIFECYCLE_INVALID_ARGUMENT ? MC_WORLD_STORAGE_INVALID_ARGUMENT
            : frame.status == MC_CHUNK_LIFECYCLE_LIMIT          ? MC_WORLD_STORAGE_LIMIT
                                                       : MC_WORLD_STORAGE_UNSUPPORTED_STATE;
        runtime_error(&frame.cause, status, "runtime lifecycle result");
    }
    if (error != NULL)
        *error = frame;
    return frame.status;
}

static mc_chunk_lifecycle_status lifecycle_attempt(mc_world_runtime *runtime, bool force,
                                                   int32_t pass, bool *out,
                                                   lifecycle_operation operation,
                                                   mc_world_runtime_lifecycle_error *error) {
    return lifecycle_attempt_progress(runtime, force, pass, out, operation, error, NULL);
}

mc_chunk_lifecycle_status
mc_world_runtime_save_with_progress_detailed(mc_world_runtime *runtime, bool force, void *owner,
                                             mc_world_save_progress_callback callback,
                                             mc_world_runtime_lifecycle_error *error) {
    if (runtime == NULL)
        return lifecycle_attempt(runtime, force, 0, NULL, LIFECYCLE_SAVE_WORLD, error);
    /* A public progress callback receives the actual mutable Chunk descriptor
     * and may retain it after return, including after a failed save. */
    if (callback != NULL)
        export_cache_bindings(
            runtime, runtime->saving.chunks == NULL ? NULL : runtime->saving.chunks->cache);
    mc_world_save_context selected = runtime->saving;
    selected.progress = owner;
    selected.report_progress = callback;
    return lifecycle_attempt_progress(runtime, force, 0, NULL, LIFECYCLE_SAVE_WORLD, error,
                                      &selected);
}

typedef struct source_stage_progress {
    void *owner;
    mc_world_runtime_save_stage_callback callback;
} source_stage_progress;

static mc_chunk_callback_result source_stage_progress_call(void *owner,
                                                           const mc_world_save_context *context,
                                                           mc_world_save_stage stage) {
    (void)context;
    source_stage_progress *progress = owner;
    return progress->callback(progress->owner, stage);
}

mc_chunk_lifecycle_status
mc_world_runtime_save_stages_detailed(mc_world_runtime *runtime, bool force, void *owner,
                                      mc_world_runtime_save_stage_callback callback,
                                      mc_world_runtime_lifecycle_error *error) {
    if (runtime == NULL)
        return lifecycle_attempt(runtime, force, 0, NULL, LIFECYCLE_SAVE_WORLD, error);
    if (runtime->construction.mode != MC_WORLD_RUNTIME_GAME) {
        mc_world_runtime_lifecycle_error frame;
        lifecycle_error_init(&frame);
        frame.status = MC_CHUNK_LIFECYCLE_INVALID_ARGUMENT;
        runtime_error(&frame.cause, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "Source stage progress requires GAME World");
        if (error != NULL)
            *error = frame;
        return frame.status;
    }
    source_stage_progress progress = {owner, callback};
    mc_world_save_context selected = runtime->saving;
    selected.progress = callback == NULL ? owner : &progress;
    selected.report_progress = callback == NULL ? NULL : source_stage_progress_call;
    return lifecycle_attempt_progress(runtime, force, 0, NULL, LIFECYCLE_SAVE_WORLD, error,
                                      &selected);
}

mc_chunk_lifecycle_status
mc_world_runtime_save_chunks_detailed(mc_world_runtime *runtime, bool force, bool *completed,
                                      mc_world_runtime_lifecycle_error *error) {
    return lifecycle_attempt(runtime, force, 0, completed, LIFECYCLE_SAVE_CHUNKS, error);
}

mc_chunk_lifecycle_status mc_world_runtime_save_detailed(mc_world_runtime *runtime, bool force,
                                                         mc_world_runtime_lifecycle_error *error) {
    return lifecycle_attempt(runtime, force, 0, NULL, LIFECYCLE_SAVE_WORLD, error);
}

mc_chunk_lifecycle_status
mc_world_runtime_save_client_detailed(mc_world_runtime *runtime, int32_t pass, bool *completed,
                                      mc_world_runtime_lifecycle_error *error) {
    return lifecycle_attempt(runtime, false, pass, completed, LIFECYCLE_SAVE_CLIENT, error);
}

mc_chunk_lifecycle_status
mc_world_runtime_maintain_detailed(mc_world_runtime *runtime, bool *provider_result,
                                   mc_world_runtime_lifecycle_error *error) {
    return lifecycle_attempt(runtime, false, 0, provider_result, LIFECYCLE_MAINTAIN, error);
}

mc_chunk_lifecycle_status mc_world_runtime_maintain_tick(mc_world_runtime *runtime,
                                                         mc_world_runtime_lifecycle_error *error) {
    bool ignored;
    return lifecycle_attempt(runtime, false, 0, &ignored, LIFECYCLE_TICK_MAINTENANCE, error);
}

mc_chunk_lifecycle_status mc_world_runtime_save_chunks(mc_world_runtime *runtime, bool force,
                                                       bool *completed) {
    return mc_world_runtime_save_chunks_detailed(runtime, force, completed, NULL);
}

mc_chunk_lifecycle_status mc_world_runtime_save(mc_world_runtime *runtime, bool force) {
    return mc_world_runtime_save_detailed(runtime, force, NULL);
}

mc_chunk_lifecycle_status mc_world_runtime_save_client(mc_world_runtime *runtime, int32_t pass,
                                                       bool *completed) {
    return mc_world_runtime_save_client_detailed(runtime, pass, completed, NULL);
}

mc_chunk_lifecycle_status
mc_world_runtime_finish_maintenance(mc_world_runtime *runtime,
                                    mc_world_runtime_lifecycle_error *error) {
    return lifecycle_attempt(runtime, false, 0, NULL, LIFECYCLE_FINISH_MAINTENANCE, error);
}

mc_chunk_lifecycle_status mc_world_runtime_maintain(mc_world_runtime *runtime,
                                                    bool *provider_result) {
    return mc_world_runtime_maintain_detailed(runtime, provider_result, NULL);
}

mc_world_storage_status mc_world_runtime_free(mc_world_runtime *runtime,
                                              mc_world_storage_error *error) {
    if (runtime == NULL)
        return runtime_error(error, MC_WORLD_STORAGE_OK, NULL);
    if (runtime->active_calls != 0 || runtime->local_leases != 0)
        return runtime_error(error, MC_WORLD_STORAGE_BUSY, "runtime call or local lease active");
    if (runtime->persistent_bindings != 0)
        return runtime_error(error, MC_WORLD_STORAGE_BUSY, "runtime persistent binding active");
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME &&
        mc_world_store_has_chunks_for_world(runtime->fields.w, runtime))
        return runtime_error(error, MC_WORLD_STORAGE_BUSY, "runtime Chunk binding active");
    if (runtime->construction.mode == MC_WORLD_RUNTIME_GAME)
        return mc_world_runtime_game_free(runtime, error);
    if (!mc_chunk_acquire_validate(&runtime->acquisition))
        return runtime_error(error, MC_WORLD_STORAGE_INVALID_ARGUMENT, "invalid runtime bindings");
    if (runtime->options.cache->count != 0 || runtime->options.cache->insertion_count != 0 ||
        runtime->options.pending->count != 0)
        return runtime_error(error, MC_WORLD_STORAGE_BUSY, "runtime cache or pending is nonempty");
    mc_world_storage_status status =
        mc_world_store_unregister_cache(runtime->options.store, runtime->options.cache, error);
    if (status != MC_WORLD_STORAGE_OK)
        return status;
    mc_world_info_release(runtime->fields.x);
    free(runtime);
    return runtime_error(error, MC_WORLD_STORAGE_OK, NULL);
}
