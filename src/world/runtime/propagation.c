#include "mc/world/runtime/propagation.h"

#include "../../block/registry/runtime_internal.h"
#include "../../platform/text/stdout.h"
#include "../chunk/object_state_internal.h"
#include "../storage/objects_internal.h"
#include "block_queries_internal.h"
#include "chunk_provider_state_internal.h"
#include "construction_internal.h"
#include "lighting_execution_internal.h"
#include "lighting_internal.h"
#include "mc/core/java/java.h"
#include "mc/world/chunk/nibbles.h"
#include "runtime_internal.h"
#include "saved_light_internal.h"
#include "world_access_internal.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct light_chunk {
    mc_chunk_state *state;
    mc_world_chunk *object;
    mc_world_store *store;
    bool leased;
} light_chunk;

static mc_registry_error empty_registry(void) {
    return (mc_registry_error){.initializer_pc = -1,
                               .block_id = -1,
                               .constructor_pc = -1,
                               .active_initializer_pc = -1,
                               .item_argument = -1};
}

static void init_error(mc_world_light_operation_error *frame) {
    memset(frame, 0, sizeof(*frame));
    frame->registry = empty_registry();
    frame->query.registry = empty_registry();
    frame->acquisition.registry = empty_registry();
}

static bool failed(mc_world_light_operation_error *frame, mc_world_storage_status status,
                   const char *operation) {
    frame->status = status;
    frame->operation = operation;
    frame->cause = (mc_world_storage_error){status, operation, 0};
    return false;
}

static bool storage_failed(mc_world_light_operation_error *frame, mc_world_storage_error cause) {
    frame->status = cause.status;
    frame->operation = cause.operation;
    frame->cause = cause;
    return false;
}

static bool registry_failed(mc_world_runtime *world, mc_world_light_operation_error *frame,
                            mc_registry_error cause, const char *operation) {
    frame->registry = cause;
    frame->status =
        mc_world_runtime_registry_result(world, cause.status, &cause, operation, &frame->cause);
    frame->operation = frame->cause.operation;
    return false;
}

static bool same_class(mc_world_runtime *world, const mc_world_light_type *type) {
    return type == NULL ||
           (world->classes != NULL && world->classes->light_types_initialized &&
            (type == &world->classes->light_types[0] || type == &world->classes->light_types[1]));
}

static bool admit(mc_world_runtime *world, const mc_world_light_type *type, bool has_out,
                  mc_world_light_operation_error *frame) {
    if (world == NULL || !has_out)
        return failed(frame, MC_WORLD_STORAGE_INVALID_ARGUMENT, "World propagation arguments");
    if (world->construction.mode != MC_WORLD_RUNTIME_GAME ||
        world->construction.phase == MC_WORLD_RUNTIME_RETIRED)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE, "World propagation phase");
    if (!same_class(world, type))
        return failed(frame, MC_WORLD_STORAGE_INVALID_ARGUMENT, "World propagation Light class");
    mc_world_storage_error cause = {0};
    if (mc_world_runtime_call_enter(world, &cause) != MC_WORLD_STORAGE_OK)
        return storage_failed(frame, cause);
    return true;
}

static mc_world_storage_status finish(mc_world_runtime *world,
                                      mc_world_light_operation_error *frame,
                                      mc_world_light_operation_error *error) {
    const mc_world_storage_status status = frame->status;
    if (status != MC_WORLD_STORAGE_OK)
        world->last_error = frame->cause;
    mc_world_runtime_call_leave(world);
    if (error != NULL) {
        if (status == MC_WORLD_STORAGE_OK)
            init_error(error);
        else
            *error = *frame;
    }
    return status;
}

static void release(light_chunk *chunk) {
    if (chunk->leased)
        (void)mc_world_store_release_chunk(chunk->store, chunk->state, NULL);
    *chunk = (light_chunk){0};
}

static void capture_acquisition(mc_world_light_operation_error *frame,
                                const mc_world_runtime_acquisition_error *detail) {
    frame->acquisition = (mc_world_light_acquisition_error){
        .status = detail->status,
        .cause = detail->cause,
        .registry = detail->registry,
        .tile_entity = detail->tile_entity,
        .batch = detail->batch,
        .activation_bytecode = detail->activation_bytecode,
        .activation_world_bytecode = detail->activation_world_bytecode,
        .load_bytecode = detail->load_bytecode,
        .load_builder_bytecode = detail->load_builder_bytecode,
        .load_entity = detail->load_entity,
        .population = detail->population,
        .source_chunk = detail->source_chunk};
}

static void capture_acquisition_success(mc_world_light_operation_error *frame) {
    /* init_error leaves the unreached child zeroed. The first completed GET
     * changes its descendants to the canonical acquisition baseline; later
     * successes keep that same value. Failures exit immediately after their
     * full receipt is captured, so the batch sentinel distinguishes these
     * two live success states without another per-voxel diagnostic copy. */
    if (frame->acquisition.batch.index != SIZE_MAX) {
        mc_live_tile_entities_error_init(&frame->acquisition.tile_entity);
        mc_world_entity_load_error_init(&frame->acquisition.load_entity);
        mc_world_entity_batch_error_init(&frame->acquisition.batch);
    }
}

static bool block_get(mc_world_runtime *world, int32_t x, int32_t y, int32_t z, int32_t *out,
                      mc_world_light_operation_error *frame) {
    mc_world_runtime_acquisition_error detail;
    mc_world_storage_error cause = {0};
    const mc_world_storage_status status =
        mc_world_runtime_block_get_failure(world, x, y, z, out, &cause, &detail);
    if (status == MC_WORLD_STORAGE_OK) {
        capture_acquisition_success(frame);
        return true;
    }
    capture_acquisition(frame, &detail);
    return storage_failed(frame, cause);
}

static bool acquire_object(mc_world_runtime *world, light_chunk *out,
                           mc_world_light_operation_error *frame, bool lease) {
    mc_world_storage_error cause = {0};
    capture_acquisition_success(frame);
    frame->provider_bytecode = 0;
    if (out->state == NULL)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "World propagation Chunk receiver");
    if (out->state->blank)
        return true;
    out->store = world->fields.w;
    const mc_world_storage_status status =
        lease ? mc_world_store_lease_chunk_object(out->store, out->state, &out->object, &cause)
              : mc_world_store_borrow_chunk_object(out->store, out->state, &out->object, &cause);
    if (status != MC_WORLD_STORAGE_OK)
        return storage_failed(frame, cause);
    if (out->object == NULL)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "World propagation concrete Chunk");
    out->leased = lease;
    return true;
}

/* Capture the actual separate getter result and protect a normal Chunk across
 * reached Registry initialization/callback reentry. Do not preflight payloads. */
static bool acquire(mc_world_runtime *world, int32_t chunk_x, int32_t chunk_z, light_chunk *out,
                    mc_world_light_operation_error *frame) {
    frame->provider_bytecode = 6;
    if (world->fields.v == NULL)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "World propagation getter provider");
    const mc_chunk_provider *const provider = world->fields.v;
    /* Inspect only the four live bindings needed by this getter. The full
     * provider view has no callbacks and adds unrelated descriptor copies. */
    if (provider->world != world || &provider->cache != world->acquisition.cache ||
        &provider->pending != world->acquisition.pending || provider->store != world->options.store)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "World propagation replacement provider binding");
    mc_world_runtime_acquisition_error detail;
    mc_chunk_acquire_status status =
        mc_world_runtime_get_failure(world, chunk_x, chunk_z, &out->state, &detail);
    if (status != MC_CHUNK_ACQUIRE_OK) {
        capture_acquisition(frame, &detail);
        if (frame->acquisition.cause.status != MC_WORLD_STORAGE_OK)
            return storage_failed(frame, frame->acquisition.cause);
        return failed(frame,
                      status == MC_CHUNK_ACQUIRE_LIMIT || status == MC_CHUNK_ACQUIRE_PARTIAL_LIMIT
                          ? MC_WORLD_STORAGE_LIMIT
                          : MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "World propagation getter acquisition");
    }
    return acquire_object(world, out, frame, true);
}

static bool contains(mc_world_runtime *world, int32_t chunk_x, int32_t chunk_z, bool *out,
                     mc_world_light_operation_error *frame) {
    frame->provider_bytecode = 6;
    mc_world_storage_error cause = {0};
    if (mc_world_runtime_chunk_provider_contains(world, chunk_x, chunk_z, out, &cause) !=
        MC_WORLD_STORAGE_OK)
        return storage_failed(frame, cause);
    frame->provider_bytecode = 0;
    return true;
}

static bool outside(int32_t x, int32_t z) {
    return x < -32000000 || x >= 32000000 || z < -32000000 || z > 32000000;
}

static bool type_get(mc_world_runtime *world, mc_light_kind kind, const mc_world_light_type **out,
                     mc_world_light_operation_error *frame) {
    mc_world_runtime_classes *classes = world->classes;
    if (classes != NULL && classes->light_types_initialized) {
        *out = classes->light_statics[kind == MC_LIGHT_SKY ? 0u : 1u];
        return true;
    }
    mc_world_storage_error cause = {0};
    if (mc_world_runtime_light_type_get(classes, kind, out, &cause) != MC_WORLD_STORAGE_OK)
        return storage_failed(frame, cause);
    return true;
}

static inline bool read_sky_height(const mc_world_chunk *chunk, int32_t x, int32_t y, int32_t z,
                                   bool *out, mc_world_light_operation_error *frame) {
    frame->sky_bytecode = 83;
    frame->chunk_bytecode = 10;
    if (chunk->h == NULL)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "Chunk propagation sky exposure height backing");
    const size_t index = ((size_t)((uint32_t)z & 15u) << 4u) | ((uint32_t)x & 15u);
    *out = y >= (int32_t)chunk->h[index];
    frame->sky_bytecode = frame->chunk_bytecode = 0;
    return true;
}

static bool sky_exposed(mc_world_runtime *world, int32_t x, int32_t y, int32_t z, bool *out,
                        mc_world_light_operation_error *frame,
                        const mc_world_chunk **resident_chunk) {
    if (outside(x, z) || y < 0) {
        *out = false;
        return true;
    }
    if (y >= 128) {
        *out = true;
        return true;
    }
    const int32_t chunk_x = mc_java_i32_shr(x, 4), chunk_z = mc_java_i32_shr(z, 4);
    light_chunk chunk = {0};
    bool ok;
    const bool resident =
        mc_chunk_provider_cache_resident_get(world, chunk_x, chunk_z, &chunk.state);
    if (resident) {
        /* The resident entry proves presence and GET. Only the height read
         * follows the Store borrow, with no callback or provider work. */
        frame->sky_bytecode = 63;
        ok = acquire_object(world, &chunk, frame, false);
    } else {
        bool present;
        frame->sky_bytecode = 48;
        if (!contains(world, chunk_x, chunk_z, &present, frame))
            return false;
        if (!present) {
            *out = false;
            frame->sky_bytecode = 0;
            return true;
        }
        frame->sky_bytecode = 63;
        ok = acquire(world, chunk_x, chunk_z, &chunk, frame);
    }
    bool value = false;
    if (ok && !chunk.state->blank) {
        ok = read_sky_height(chunk.object, x, y, z, &value, frame);
        if (ok && resident && resident_chunk != NULL)
            *resident_chunk = chunk.object;
    }
    release(&chunk);
    if (ok) {
        *out = value;
        frame->sky_bytecode = frame->chunk_bytecode = 0;
    }
    return ok;
}

static bool nibble_set(mc_world_chunk_nibble *owner, int32_t x, int32_t y, int32_t z, int32_t value,
                       mc_world_light_operation_error *frame) {
    if (owner == NULL || owner->a == NULL)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "Chunk propagation Nibble backing");
    const int32_t cell = mc_java_i32_shl(x, 11) | mc_java_i32_shl(z, 7) | y;
    const int32_t index = mc_java_i32_shr(cell, 1);
    if (index < 0 || (size_t)index >= owner->length)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE, "Chunk propagation Nibble index");
    const unsigned int shift = ((uint32_t)cell & 1u) * 4u;
    owner->a[(size_t)index] = (uint8_t)(((uint32_t)owner->a[(size_t)index] & ~(15u << shift)) |
                                        (((uint32_t)value & 15u) << shift));
    return true;
}

static bool saved_set(mc_world_runtime *world, const mc_world_light_type *type, int32_t x,
                      int32_t y, int32_t z, int32_t value, mc_world_light_operation_error *frame) {
    if (outside(x, z) || y < 0 || y >= 128)
        return true;
    const int32_t chunk_x = mc_java_i32_shr(x, 4), chunk_z = mc_java_i32_shr(z, 4);
    light_chunk chunk = {0};
    bool ok;
    if (mc_chunk_provider_cache_resident_get(world, chunk_x, chunk_z, &chunk.state)) {
        frame->setter_bytecode = 63;
        /* The resident entry proves presence and GET. Keep the lease through
         * Light class use and every WorldAccess callback. */
        ok = acquire_object(world, &chunk, frame, true);
    } else {
        bool present;
        frame->setter_bytecode = 48;
        if (!contains(world, chunk_x, chunk_z, &present, frame))
            return false;
        if (!present) {
            frame->setter_bytecode = 0;
            return true;
        }
        frame->setter_bytecode = 63;
        ok = acquire(world, chunk_x, chunk_z, &chunk, frame);
    }
    if (!ok) {
        release(&chunk);
        return false;
    }
    frame->setter_bytecode = 83;
    if (!chunk.state->blank) {
        chunk.state->dirty = true; /* lm.o2 precedes Light getstatic6. */
        const mc_world_light_type *selected;
        frame->chunk_bytecode = 6;
        ok = type_get(world, MC_LIGHT_SKY, &selected, frame);
        if (ok && type == selected) {
            frame->chunk_bytecode = 22;
            ok = nibble_set(chunk.object->f, (int32_t)((uint32_t)x & 15u), y,
                            (int32_t)((uint32_t)z & 15u), value, frame);
        } else if (ok) {
            frame->chunk_bytecode = 29;
            ok = type_get(world, MC_LIGHT_BLOCK, &selected, frame);
            if (ok && type == selected) {
                frame->chunk_bytecode = 45;
                ok = nibble_set(chunk.object->g, (int32_t)((uint32_t)x & 15u), y,
                                (int32_t)((uint32_t)z & 15u), value, frame);
            }
        }
    }
    if (ok) {
        frame->chunk_bytecode = 0;
        for (size_t index = 0;; ++index) {
            mc_world_access *access = NULL;
            bool has = false;
            mc_world_storage_error cause = {0};
            frame->setter_bytecode = 95;
            if (!mc_world_access_next(world, index, 95, 109, 114, &access, &has,
                                      &frame->world_access_bytecode, &cause)) {
                frame->setter_bytecode = frame->world_access_bytecode;
                ok = storage_failed(frame, cause);
                break;
            }
            if (!has)
                break;
            frame->setter_bytecode = frame->world_access_bytecode = 121;
            const mc_world_storage_status status = mc_world_access_call_cell(
                access, world, x, y, z, &cause, &frame->world_access_failure);
            mc_world_access_release_held(access);
            if (status != MC_WORLD_STORAGE_OK) {
                ok = storage_failed(frame, mc_world_access_callback_error(status, cause));
                break;
            }
        }
    }
    release(&chunk);
    if (ok)
        frame->setter_bytecode = frame->world_access_bytecode = 0;
    return ok;
}

static bool saved(mc_world_runtime *world, const mc_world_light_type *type, int32_t x, int32_t y,
                  int32_t z, int32_t *out, mc_world_light_operation_error *frame) {
    if (mc_world_runtime_saved_light_canonical(world, type, x, y, z, out, &frame->query) !=
        MC_WORLD_STORAGE_OK)
        return storage_failed(frame, frame->query.cause);
    return true;
}

static inline bool saved_max(mc_world_runtime *world, const mc_world_light_type *type, int32_t x,
                             int32_t y, int32_t z, unsigned int pc, int32_t *target,
                             mc_world_light_operation_error *frame, mc_saved_light_view *view) {
    int32_t sample;
    frame->region_bytecode = pc;
    if (view != NULL) {
        if (mc_world_runtime_saved_light_with_view(world, type, x, y, z, &sample, &frame->query,
                                                   view) != MC_WORLD_STORAGE_OK)
            return storage_failed(frame, frame->query.cause);
    } else if (!saved(world, type, x, y, z, &sample, frame))
        return false;
    if (sample > *target)
        *target = sample;
    return true;
}

static inline int32_t read_nibble(const uint8_t *bytes, size_t cell) {
    return (int32_t)(((uint32_t)bytes[cell >> 1u] >> ((cell & 1u) * 4u)) & 15u);
}

static inline bool saved_neighbors_inside_chunk(mc_world_runtime *world,
                                                const mc_world_chunk_nibble *plane, size_t cell,
                                                size_t first, size_t end, int32_t *target) {
    if (plane == NULL || plane->a == NULL || plane->length < MC_CHUNK_NIBBLE_BYTES)
        return false;

    if (first == 0 && end == 6) {
        /* Interior X and Z neighbors have the same nibble parity. */
        const uint8_t *bytes = plane->a;
        const size_t index = cell >> 1u;
        const unsigned int shift = (unsigned int)(cell & 1u) * 4u;
        const int32_t west = ((uint32_t)bytes[index - 1024u] >> shift) & 15u;
        const int32_t east = ((uint32_t)bytes[index + 1024u] >> shift) & 15u;
        const int32_t north = ((uint32_t)bytes[index - 64u] >> shift) & 15u;
        const int32_t south = ((uint32_t)bytes[index + 64u] >> shift) & 15u;
        const int32_t below = read_nibble(bytes, cell - 1u);
        const int32_t above = read_nibble(bytes, cell + 1u);
        const int32_t horizontal_x = west > east ? west : east;
        const int32_t horizontal_z = north > south ? north : south;
        const int32_t horizontal = horizontal_x > horizontal_z ? horizontal_x : horizontal_z;
        const int32_t vertical = below > above ? below : above;
        const int32_t brightest = horizontal > vertical ? horizontal : vertical;
        if (brightest > *target)
            *target = brightest;
        mc_chunk_provider_cache_count_repeated_gets(world->fields.v, 6);
        return true;
    }

    /* The last ordinary read proved this entry. Sample only neighbors
     * in the same Chunk and still count each logical read. */
    const size_t neighbors[] = {cell - 2048u, cell + 2048u, cell - 1u,
                                cell + 1u,    cell - 128u,  cell + 128u};
    for (size_t i = first; i < end; ++i) {
        const size_t next = neighbors[i];
        const int32_t sample = read_nibble(plane->a, next);
        if (sample > *target)
            *target = sample;
    }
    mc_chunk_provider_cache_count_repeated_gets(world->fields.v, end - first);
    return true;
}

static bool saved_z_edge_max(mc_world_runtime *world, const mc_world_light_type *type, int32_t x,
                             int32_t y, int32_t z, size_t cell, int32_t *target,
                             mc_world_light_operation_error *frame) {
    mc_saved_light_view view = {0};
    if (mc_world_runtime_saved_light_with_view(world, type, mc_java_i32_sub(x, 1), y, z, target,
                                               &frame->query, &view) != MC_WORLD_STORAGE_OK)
        return storage_failed(frame, frame->query.cause);
    /* +X, -Y and +Y stay here. -Z also stays here at the high edge. */
    const bool low_z = ((uint32_t)z & 15u) == 0;
    const bool sampled = low_z
                             ? saved_neighbors_inside_chunk(world, view.plane, cell, 1, 4, target)
                             : saved_neighbors_inside_chunk(world, view.plane, cell, 1, 5, target);
    if (!sampled &&
        (!saved_max(world, type, mc_java_i32_add(x, 1), y, z, 393, target, frame, NULL) ||
         !saved_max(world, type, x, mc_java_i32_sub(y, 1), z, 411, target, frame, NULL) ||
         !saved_max(world, type, x, mc_java_i32_add(y, 1), z, 429, target, frame, NULL)))
        return false;
    if ((low_z || !sampled) &&
        !saved_max(world, type, x, y, mc_java_i32_sub(z, 1), 447, target, frame, NULL))
        return false;
    return saved_max(world, type, x, y, mc_java_i32_add(z, 1), 465, target, frame, NULL);
}

static inline bool saved_neighbor_max(mc_world_runtime *world, const mc_world_light_type *type,
                                      int32_t x, int32_t y, int32_t z, mc_saved_light_view *center,
                                      int32_t *target, mc_world_light_operation_error *frame) {
    const uint32_t local_x = (uint32_t)x & 15u;
    const uint32_t local_z = (uint32_t)z & 15u;
    const int32_t previous_x = mc_java_i32_sub(x, 1);
    const bool interior_yz = local_z - 1u < 14u && (uint32_t)y - 1u < 126u;
    const size_t cell = (local_x << 11u) | (local_z << 7u) | (uint32_t)y;
    mc_saved_light_view view = {0};
    frame->region_bytecode = 375;
    const bool interior = interior_yz && local_x - 1u < 14u;
    if (interior && center->object != NULL &&
        saved_neighbors_inside_chunk(world, center->plane, cell, 0, 6, target)) {
        frame->region_bytecode = 465;
        return true;
    }
    /* Any further query may change the current provider entry. */
    center->object = NULL;
    if (interior) {
        if (mc_world_runtime_saved_light_with_view(world, type, previous_x, y, z, target,
                                                   &frame->query, &view) != MC_WORLD_STORAGE_OK)
            return storage_failed(frame, frame->query.cause);
        if (saved_neighbors_inside_chunk(world, view.plane, cell, 1, 6, target)) {
            frame->region_bytecode = 465;
            return true;
        }
    } else if (local_x - 1u < 14u && (uint32_t)y - 1u < 126u) {
        /* Only a Z edge remains after the interior check above. */
        return saved_z_edge_max(world, type, x, y, z, cell, target, frame);
    } else if (!saved(world, type, previous_x, y, z, target, frame))
        return false;
    /* At an X boundary, take a fresh proof after the read across the
     * boundary. A proof from before that read can refer to a stale entry. */
    const bool low_x = interior_yz && local_x == 0;
    const bool high_x = interior_yz && local_x == 15;
    if (!saved_max(world, type, mc_java_i32_add(x, 1), y, z, 393, target, frame, NULL) ||
        !saved_max(world, type, x, mc_java_i32_sub(y, 1), z, 411, target, frame,
                   low_x ? &view : NULL))
        return false;
    if (low_x && saved_neighbors_inside_chunk(world, view.plane, cell, 3, 6, target)) {
        frame->region_bytecode = 465;
        return true;
    }
    if (!saved_max(world, type, x, mc_java_i32_add(y, 1), z, 429, target, frame,
                   high_x ? &view : NULL))
        return false;
    if (high_x && saved_neighbors_inside_chunk(world, view.plane, cell, 4, 6, target)) {
        frame->region_bytecode = 465;
        return true;
    }
    return saved_max(world, type, x, y, mc_java_i32_sub(z, 1), 447, target, frame, NULL) &&
           saved_max(world, type, x, y, mc_java_i32_add(z, 1), 465, target, frame, NULL);
}

static bool opacity_active(mc_world_runtime *world, mc_registry_classes *classes, int32_t id,
                           int32_t *out, mc_world_light_operation_error *frame) {
    mc_registry_error cause;
    if (classes == NULL) {
        cause = empty_registry();
        cause.status = MC_REGISTRY_UNIMPLEMENTED_DEPENDENCY;
        cause.message = "World light Block.q Registry binding";
        return registry_failed(world, frame, cause, cause.message);
    }
    mc_registry_block_q_view array;
    if (mc_registry_block_q_get(classes, &array, &cause) != MC_REGISTRY_OK)
        return registry_failed(world, frame, cause, "World light Block.q active use");
    frame->region_bytecode = 282;
    if (mc_registry_block_q_at(&array, id, out, &cause) != MC_REGISTRY_OK)
        return registry_failed(world, frame, cause, "World light captured Block.q element");
    return true;
}

static bool emission(mc_world_runtime *world, int32_t id, int32_t *out, unsigned int get_pc,
                     unsigned int at_pc, bool region, mc_world_light_operation_error *frame) {
    unsigned int *pc = region ? &frame->region_bytecode : &frame->point_bytecode;
    *pc = get_pc;
    mc_registry_classes *classes = mc_world_runtime_registry(world);
    if (mc_registry_block_s_read_ready(classes, id, out)) {
        *pc = at_pc;
        return true;
    }
    mc_registry_error cause;
    if (classes == NULL) {
        cause = empty_registry();
        cause.status = MC_REGISTRY_UNIMPLEMENTED_DEPENDENCY;
        cause.message = "World light Block.s Registry binding";
        return registry_failed(world, frame, cause, cause.message);
    }
    mc_registry_block_s_view array;
    if (mc_registry_block_s_get(classes, &array, &cause) != MC_REGISTRY_OK)
        return registry_failed(world, frame, cause, "World light Block.s active use");
    *pc = at_pc;
    if (mc_registry_block_s_at(&array, id, out, &cause) != MC_REGISTRY_OK)
        return registry_failed(world, frame, cause, "World light captured Block.s element");
    return true;
}

static bool recheck(mc_world_runtime *world, const mc_world_light_type *type, int32_t x, int32_t y,
                    int32_t z, int32_t hint, mc_world_light_operation_error *frame) {
    frame->point_bytecode = 4;
    mc_world_provider_fields dimension;
    if (mc_world_provider_fields_get(world->fields.t, &dimension) != MC_WORLD_PROVIDER_OK)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                      "World light point Dimension receiver");
    const mc_world_light_type *selected;
    if (dimension.e) {
        frame->point_bytecode = 11;
        if (!type_get(world, MC_LIGHT_SKY, &selected, frame))
            return false;
        if (type == selected) {
            frame->point_bytecode = 0;
            return true;
        }
    }
    frame->point_bytecode = 23;
    bool present = false;
    if (y >= 0 && y < 128) {
        frame->presence_bytecode = 20;
        if (!contains(world, mc_java_i32_shr(x, 4), mc_java_i32_shr(z, 4), &present, frame))
            return false;
        frame->presence_bytecode = 0;
    }
    if (!present) {
        frame->point_bytecode = 0;
        return true;
    }
    const mc_world_chunk *resident_chunk = NULL;
    frame->point_bytecode = 31;
    if (!type_get(world, MC_LIGHT_SKY, &selected, frame))
        return false;
    if (type == selected) {
        bool exposed;
        frame->point_bytecode = 42;
        if (!sky_exposed(world, x, y, z, &exposed, frame, &resident_chunk))
            return false;
        if (exposed)
            hint = 15;
    } else {
        frame->point_bytecode = 56;
        if (!type_get(world, MC_LIGHT_BLOCK, &selected, frame))
            return false;
        if (type == selected) {
            frame->point_bytecode = 67;
            int32_t id;
            if (!block_get(world, x, y, z, &id, frame))
                return false;
            int32_t intrinsic;
            if (!emission(world, id, &intrinsic, 72, 77, false, frame))
                return false;
            if (intrinsic > hint) {
                /* The second getstatic/iaload is source-visible; do not reuse. */
                if (!emission(world, id, &hint, 83, 88, false, frame))
                    return false;
            }
        }
    }
    frame->point_bytecode = 97;
    int32_t current;
    const mc_world_chunk_nibble *plane = resident_chunk == NULL ? NULL : resident_chunk->f;
    const size_t cell = (((uint32_t)x & 15u) << 11u) | (((uint32_t)z & 15u) << 7u) | (uint32_t)y;
    /* The height read just proved the same coordinates and borrowed this
     * Chunk. No operation since then can change its selected Sky plane. */
    if (plane != NULL && plane->a != NULL && (cell >> 1u) < plane->length && type != NULL &&
        same_class(world, type) && world->construction.mode == MC_WORLD_RUNTIME_GAME &&
        world->construction.phase != MC_WORLD_RUNTIME_RETIRED &&
        world->active_calls < SIZE_MAX - 1u) {
        current = read_nibble(plane->a, cell);
        mc_chunk_provider_cache_count_repeated_gets(world->fields.v, 1);
    } else if (!saved(world, type, x, y, z, &current, frame))
        return false;
    if (current != hint) {
        frame->point_bytecode = 115;
        mc_light_bounds bounds = {x, y, z, x, y, z};
        mc_light_submit_result submitted;
        if (mc_world_runtime_light_submit_failure(world, type, &bounds, true, &submitted,
                                                  &frame->submit) != MC_WORLD_STORAGE_OK)
            return storage_failed(frame, frame->submit.cause);
    }
    frame->point_bytecode = 0;
    return true;
}

static bool step(size_t *remaining, mc_world_light_operation_error *frame) {
    if (*remaining == 0)
        return failed(frame, MC_WORLD_STORAGE_LIMIT, "World light propagation native work budget");
    --*remaining;
    return true;
}

static bool area_present(mc_world_runtime *world, int32_t x, int32_t z, bool *out,
                         mc_world_light_operation_error *frame) {
    const int32_t min_x = mc_java_i32_shr(mc_java_i32_sub(x, 1), 4);
    const int32_t max_x = mc_java_i32_shr(mc_java_i32_add(x, 1), 4);
    const int32_t min_z = mc_java_i32_shr(mc_java_i32_sub(z, 1), 4);
    const int32_t max_z = mc_java_i32_shr(mc_java_i32_add(z, 1), 4);
    /* Y=-1..1 passes the actual area's Y gate. Chunk coordinates from a
     * signed >>4 cannot overflow this inclusive loop's increment. */
    for (int32_t cx = min_x; cx <= max_x; ++cx)
        for (int32_t cz = min_z; cz <= max_z; ++cz) {
            bool present;
            frame->presence_bytecode = 69;
            if (!contains(world, cx, cz, &present, frame))
                return false;
            if (!present) {
                *out = false;
                frame->presence_bytecode = 0;
                return true;
            }
        }
    *out = true;
    frame->presence_bytecode = 0;
    return true;
}

static bool propagate(mc_world_runtime *world, mc_world_light_region *region, size_t *remaining,
                      mc_world_light_operation_error *frame) {
    mc_light_bounds *bounds = &region->fields.bounds;
    int32_t width = mc_java_i32_add(mc_java_i32_sub(bounds->max_x, bounds->min_x), 1);
    int32_t height = mc_java_i32_add(mc_java_i32_sub(bounds->max_y, bounds->min_y), 1);
    int32_t depth = mc_java_i32_add(mc_java_i32_sub(bounds->max_z, bounds->min_z), 1);
    int32_t volume = mc_java_i32_mul(mc_java_i32_mul(width, height), depth);
    if (volume > 32768) {
        frame->region_bytecode = 57;
        static const char diagnostic[] = "Light too large, skipping!";
        mc_text_stdout output;
        bool io_failed = false;
        mc_text_stdout_status status = mc_text_stdout_capture(&output);
        if (status == MC_TEXT_STDOUT_OK)
            status =
                mc_text_stdout_println(&output, diagnostic, sizeof(diagnostic) - 1u, &io_failed);
        if (status != MC_TEXT_STDOUT_OK || io_failed)
            return failed(frame, MC_WORLD_STORAGE_IO_ERROR, "World light region diagnostic");
        frame->region_bytecode = 0;
        return true;
    }
    /* The original reuse flag stays false. Repeat radius presence and the
     * separate getter on every X/Z column, including repeated same chunks. */
    for (int32_t x = bounds->min_x; x <= bounds->max_x; x = mc_java_i32_add(x, 1)) {
        frame->region_bytecode = 79;
        if (!step(remaining, frame))
            return false;
        for (int32_t z = bounds->min_z; z <= bounds->max_z; z = mc_java_i32_add(z, 1)) {
            frame->region_bytecode = 151;
            if (!step(remaining, frame))
                return false;
            bool present;
            if (!area_present(world, x, z, &present, frame))
                return false;
            if (!present)
                continue;
            frame->region_bytecode = 170;
            light_chunk column = {0};
            const int32_t chunk_x = mc_java_i32_shr(x, 4), chunk_z = mc_java_i32_shr(z, 4);
            const bool ok =
                mc_chunk_provider_cache_resident_get(world, chunk_x, chunk_z, &column.state)
                    ? acquire_object(world, &column, frame, false)
                    : acquire(world, chunk_x, chunk_z, &column, frame);
            if (!ok) {
                release(&column);
                return false;
            }
            frame->region_bytecode = 177;
            const bool blank = column.state->blank;
            release(&column);
            if (blank)
                continue;
            if (bounds->min_y < 0)
                bounds->min_y = 0;
            if (bounds->max_y >= 128)
                bounds->max_y = 127;
            mc_saved_light_view view = {0};
            for (int32_t y = bounds->min_y; y <= bounds->max_y; y = mc_java_i32_add(y, 1)) {
                frame->region_bytecode = 257;
                if (!step(remaining, frame))
                    return false;
                const mc_world_light_type *type = region->fields.a;
                int32_t current;
                /* The previous cell can lend its plane only along an unchanged
                 * column. A partial plane still needs the query's exact error. */
                if (view.object != NULL && view.plane != NULL && view.plane->a != NULL &&
                    view.plane->length >= MC_CHUNK_NIBBLE_BYTES) {
                    const size_t cell =
                        (((uint32_t)x & 15u) << 11u) | (((uint32_t)z & 15u) << 7u) | (uint32_t)y;
                    current = read_nibble(view.plane->a, cell);
                    mc_chunk_provider_cache_count_repeated_gets(world->fields.v, 1);
                } else {
                    view = (mc_saved_light_view){0};
                    if (mc_world_runtime_saved_light_with_view(world, type, x, y, z, &current,
                                                               &frame->query,
                                                               &view) != MC_WORLD_STORAGE_OK)
                        return storage_failed(frame, frame->query.cause);
                }
                frame->region_bytecode = 272;
                int32_t id;
                if (view.chunk != NULL && mc_world_chunk_read_block_id(view.chunk, x, y, z, &id)) {
                    mc_chunk_provider_cache_count_repeated_gets(world->fields.v, 1);
                    capture_acquisition_success(frame);
                } else {
                    view.object = NULL;
                    if (!block_get(world, x, y, z, &id, frame))
                        return false;
                }
                frame->region_bytecode = 277;
                int32_t opacity;
                mc_registry_classes *registry = mc_world_runtime_registry(world);
                if (mc_registry_block_q_read_ready(registry, id, &opacity)) {
                    frame->region_bytecode = 282;
                } else {
                    view.object = NULL;
                    if (!opacity_active(world, registry, id, &opacity, frame))
                        return false;
                }
                if (opacity == 0)
                    opacity = 1;
                /* A surviving view has ready Light statics and an idle,
                 * ready Block Registry. Sky height and emission cannot
                 * call out before the same-Chunk neighbor reads. */
                int32_t intrinsic = 0;
                const mc_world_light_type *selected;
                frame->region_bytecode = 300;
                if (!type_get(world, MC_LIGHT_SKY, &selected, frame))
                    return false;
                if (type == selected) {
                    frame->region_bytecode = 313;
                    bool exposed;
                    if (view.object != NULL) {
                        mc_chunk_provider_cache_count_repeated_gets(world->fields.v, 1);
                        if (!read_sky_height(view.object, x, y, z, &exposed, frame))
                            return false;
                    } else if (!sky_exposed(world, x, y, z, &exposed, frame, NULL))
                        return false;
                    if (exposed)
                        intrinsic = 15;
                } else {
                    frame->region_bytecode = 330;
                    if (!type_get(world, MC_LIGHT_BLOCK, &selected, frame))
                        return false;
                    if (type == selected && !emission(world, id, &intrinsic, 336, 341, true, frame))
                        return false;
                }
                int32_t target = 0;
                if (opacity < 15 || intrinsic != 0) {
                    if (!saved_neighbor_max(world, type, x, y, z, &view, &target, frame))
                        return false;
                    target = mc_java_i32_sub(target, opacity);
                    if (target < 0)
                        target = 0;
                    if (intrinsic > target)
                        target = intrinsic;
                }
                if (current == target)
                    continue;
                /* The setter can reenter the World, replace the plane or export
                 * the provider. Never carry this borrow across a callback. */
                view.object = NULL;
                frame->region_bytecode = 575;
                if (!saved_set(world, type, x, y, z, target, frame))
                    return false;
                int32_t hint = mc_java_i32_sub(target, 1);
                if (hint < 0)
                    hint = 0;
                frame->region_bytecode = 607;
                if (!recheck(world, type, mc_java_i32_sub(x, 1), y, z, hint, frame))
                    return false;
                frame->region_bytecode = 625;
                if (!recheck(world, type, x, mc_java_i32_sub(y, 1), z, hint, frame))
                    return false;
                frame->region_bytecode = 643;
                if (!recheck(world, type, x, y, mc_java_i32_sub(z, 1), hint, frame))
                    return false;
                if (mc_java_i32_add(x, 1) >= bounds->max_x) {
                    frame->region_bytecode = 672;
                    if (!recheck(world, type, mc_java_i32_add(x, 1), y, z, hint, frame))
                        return false;
                }
                if (mc_java_i32_add(y, 1) >= bounds->max_y) {
                    frame->region_bytecode = 701;
                    if (!recheck(world, type, x, mc_java_i32_add(y, 1), z, hint, frame))
                        return false;
                }
                if (mc_java_i32_add(z, 1) >= bounds->max_z) {
                    frame->region_bytecode = 730;
                    if (!recheck(world, type, x, y, mc_java_i32_add(z, 1), hint, frame))
                        return false;
                }
            }
        }
    }
    frame->region_bytecode = 0;
    return true;
}

mc_world_storage_status mc_world_runtime_sky_exposed(mc_world_runtime *world, int32_t x, int32_t y,
                                                     int32_t z, bool *out,
                                                     mc_world_light_operation_error *error) {
    mc_world_light_operation_error frame;
    init_error(&frame);
    if (!admit(world, NULL, out != NULL, &frame)) {
        if (error != NULL)
            *error = frame;
        return frame.status;
    }
    bool value;
    if (sky_exposed(world, x, y, z, &value, &frame, NULL))
        *out = value;
    return finish(world, &frame, error);
}

mc_world_storage_status mc_world_runtime_saved_light_set(mc_world_runtime *world,
                                                         const mc_world_light_type *type, int32_t x,
                                                         int32_t y, int32_t z, int32_t value,
                                                         mc_world_light_operation_error *error) {
    mc_world_light_operation_error frame;
    init_error(&frame);
    if (!admit(world, type, true, &frame)) {
        if (error != NULL)
            *error = frame;
        return frame.status;
    }
    (void)saved_set(world, type, x, y, z, value, &frame);
    return finish(world, &frame, error);
}

mc_world_storage_status mc_world_runtime_light_recheck(mc_world_runtime *world,
                                                       const mc_world_light_type *type, int32_t x,
                                                       int32_t y, int32_t z, int32_t hint,
                                                       mc_world_light_operation_error *error) {
    mc_world_light_operation_error frame;
    init_error(&frame);
    if (!admit(world, type, true, &frame)) {
        if (error != NULL)
            *error = frame;
        return frame.status;
    }
    (void)recheck(world, type, x, y, z, hint, &frame);
    return finish(world, &frame, error);
}

static bool list(mc_world_runtime *world, mc_world_reference_list **out,
                 mc_world_light_operation_error *frame) {
    mc_world_reference_list *current = world->fields.C;
    if (current == NULL)
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE, "World drain C receiver is null");
    if (current->count > current->capacity || current->capacity > (size_t)INT32_MAX ||
        current->capacity > SIZE_MAX / sizeof(*current->items) ||
        (current->capacity != 0 && current->items == NULL))
        return failed(frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE, "World drain C metadata");
    *out = current;
    return true;
}

mc_world_storage_status mc_world_runtime_light_drain(mc_world_runtime *world, size_t max_steps,
                                                     bool *out,
                                                     mc_world_light_operation_error *error) {
    mc_world_light_operation_error frame;
    init_error(&frame);
    if (!admit(world, NULL, out != NULL, &frame)) {
        if (error != NULL)
            *error = frame;
        return frame.status;
    }
    if (world->fields.M >= 50) {
        *out = false;
        return finish(world, &frame, error);
    }
    world->fields.M = mc_java_i32_add(world->fields.M, 1);
    bool value = false;
    int32_t budget = 500;
    for (;;) {
        mc_world_reference_list *current;
        frame.drain_bytecode = 29;
        if (!list(world, &current, &frame))
            break;
        if (current->count == 0)
            break;
        budget = mc_java_i32_sub(budget, 1);
        if (budget <= 0) {
            value = true;
            break;
        }
        /* C58 captures remove's receiver before C62/size67. Neither has
         * callbacks, but keep the distinct reached validation and source PCs. */
        mc_world_reference_list *receiver = world->fields.C;
        frame.drain_bytecode = 67;
        if (!list(world, &current, &frame))
            break;
        frame.drain_bytecode = 73;
        const size_t index = current->count - 1u;
        if (receiver == NULL || index >= receiver->count) {
            (void)failed(&frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE, "World drain C remove index");
            break;
        }
        mc_world_light_region *region = receiver->items[index];
        --receiver->count;
        receiver->items[receiver->count] = NULL;
        frame.drain_bytecode = 82;
        bool ok;
        if (region == NULL)
            ok = failed(&frame, MC_WORLD_STORAGE_UNSUPPORTED_STATE, "World drain region receiver");
        else
            ok = propagate(world, region, &max_steps, &frame);
        /* The popped record is no longer queue-owned; callback clear/growth
         * only affects remaining records, so this local retires exactly once. */
        if (region != NULL) {
            free(region);
            world->construction.direct_allocation_bytes -= sizeof(*region);
        }
        if (!ok)
            break;
    }
    world->fields.M = mc_java_i32_sub(world->fields.M, 1);
    if (frame.status == MC_WORLD_STORAGE_OK)
        *out = value;
    return finish(world, &frame, error);
}
