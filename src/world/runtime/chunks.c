#include "mc/world/runtime/chunks.h"
#include "chunks_internal.h"

#include "../../block/registry/runtime_internal.h"
#include "../chunk/object_state_internal.h"
#include "../storage/generated_internal.h"
#include "mc/core/java/java.h"
#include "mc/world/dimension/world_provider.h"
#include "mutation/chunk_execution_internal.h"
#include "runtime_internal.h"

static mc_world_storage_error native_error(mc_world_storage_status status, const char *operation) {
    return (mc_world_storage_error){status, operation, 0};
}

static mc_registry_error registry_error(mc_registry_status status, const char *message) {
    return (mc_registry_error){.status = status,
                               .message = message,
                               .initializer_pc = -1,
                               .block_id = -1,
                               .constructor_pc = -1,
                               .active_initializer_pc = -1,
                               .item_argument = -1};
}

static mc_world_chunk_error empty_error(void) {
    return (mc_world_chunk_error){.registry = registry_error(MC_REGISTRY_OK, NULL)};
}

static mc_world_storage_status result(mc_world_chunk_error *out, mc_world_chunk_error *frame,
                                      mc_world_storage_error cause, unsigned int bytecode) {
    frame->status = cause.status;
    frame->operation = cause.operation;
    frame->cause = cause;
    frame->bytecode = bytecode;
    if (out != NULL)
        *out = *frame;
    return cause.status;
}

mc_world_storage_status mc_world_runtime_chunk_construct(mc_world_runtime *world, int32_t x,
                                                         int32_t z, uint8_t **blocks, size_t length,
                                                         mc_world_chunk **out,
                                                         mc_world_chunk_error *error) {
    mc_world_chunk_error frame = empty_error();
    if (world == NULL || blocks == NULL || *blocks == NULL || length != (size_t)MC_CHUNK_BLOCKS ||
        out == NULL)
        return result(
            error, &frame,
            native_error(MC_WORLD_STORAGE_INVALID_ARGUMENT, "Chunk constructor arguments"), 0);
    if (world->construction.mode != MC_WORLD_RUNTIME_GAME ||
        world->construction.phase == MC_WORLD_RUNTIME_RETIRED)
        return result(
            error, &frame,
            native_error(MC_WORLD_STORAGE_UNSUPPORTED_STATE, "Chunk constructor World phase"), 0);

    /* Catalog selection is an explicit native admission requirement, not an
     * extra source World method, Block active use or provider preflight. */
    mc_world_provider_state dimension;
    if (world->fields.w == NULL ||
        mc_world_provider_state_get(world->fields.t, &dimension) != MC_WORLD_PROVIDER_OK ||
        (dimension.kind != MC_WORLD_PROVIDER_OVERWORLD &&
         dimension.kind != MC_WORLD_PROVIDER_NETHER))
        return result(error, &frame,
                      native_error(MC_WORLD_STORAGE_UNSUPPORTED_STATE, "Chunk constructor catalog"),
                      0);

    mc_world_storage_error cause = {0};
    mc_world_storage_status status = mc_world_runtime_call_enter(world, &cause);
    if (status != MC_WORLD_STORAGE_OK)
        return result(error, &frame, cause, 0);
    mc_world_chunk *chunk = NULL;
    status = mc_world_store_create_generated(world->fields.w, world, (int32_t)dimension.kind, x, z,
                                             blocks, length, &chunk, &cause);
    /* Successful linkage already protects d against native World free. */
    if (status == MC_WORLD_STORAGE_OK)
        *out = chunk;
    mc_world_runtime_call_leave(world);
    return result(error, &frame, cause, 0);
}

static bool opacity_slow(mc_world_chunk *chunk, mc_world_runtime *world, size_t block_index,
                         unsigned int capture_pc, unsigned int byte_pc, unsigned int element_pc,
                         int32_t *out, mc_world_chunk_error *frame) {
    mc_registry_classes *classes = mc_world_runtime_registry(world);
    mc_registry_error cause;
    mc_registry_block_q_view array;
    mc_registry_status status;
    if (classes == NULL) {
        cause =
            registry_error(MC_REGISTRY_UNIMPLEMENTED_DEPENDENCY, "Chunk opacity registry binding");
        status = cause.status;
    } else
        status = mc_registry_block_q_get_failure(classes, &array, &cause);
    frame->bytecode = capture_pc;
    if (status == MC_REGISTRY_OK) {
        /* getstatic has completed, including any initializer callbacks. Only
         * now evaluate the current source b and its unsigned block byte. */
        const uint8_t *blocks = chunk->data->blocks;
        if (blocks == NULL) {
            frame->bytecode = byte_pc;
            frame->cause =
                native_error(MC_WORLD_STORAGE_UNSUPPORTED_STATE, "Chunk block array is null");
            world->last_error = frame->cause;
            return false;
        }
        const int32_t id = (int32_t)blocks[block_index];
        frame->bytecode = element_pc;
        status = mc_registry_block_q_at_failure(&array, id, out, &cause);
    }
    if (status != MC_REGISTRY_OK) {
        frame->registry = cause;
        (void)mc_world_runtime_registry_result(world, status, &cause, "Chunk opacity read",
                                               &frame->cause);
        return false;
    }
    return true;
}

static inline bool opacity(mc_world_chunk *chunk, mc_world_runtime *world, const int32_t *values,
                           const uint8_t *blocks, size_t block_index, unsigned int capture_pc,
                           unsigned int byte_pc, unsigned int element_pc, int32_t *out,
                           mc_world_chunk_error *frame) {
    if (values != NULL) {
        *out = values[blocks[block_index]];
        return true;
    }
    return opacity_slow(chunk, world, block_index, capture_pc, byte_pc, element_pc, out, frame);
}

static bool interval(mc_world_chunk *chunk, int32_t x, int32_t z, int32_t local_height,
                     unsigned int column_pc, mc_world_chunk_error *frame,
                     mc_world_mutation_chunk_execution *execution) {
    mc_world_runtime *world = chunk->d;
    int32_t height;
    frame->column_bytecode = column_pc;
    if (execution != NULL) {
        frame->interval_bytecode = 1;
        if (!mc_world_mutation_chunk_capture(
                execution, world,
                mc_world_mutation_chunk_site(execution, MC_WORLD_MUTATION_CHUNK_INTERVAL, 1)))
            return false;
    }
    frame->interval_bytecode = 6;
    if (execution == NULL) {
        if (mc_world_runtime_height_failure(world, x, z, &height, &frame->light) !=
            MC_WORLD_STORAGE_OK) {
            frame->cause = frame->light.cause;
            return false;
        }
    } else {
        if (world == NULL) {
            mc_world_mutation_chunk_null(execution, MC_WORLD_MUTATION_CHUNK_INTERVAL, 6);
            frame->cause = native_error(MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                        "Chunk interval height World receiver is null");
            return mc_world_mutation_chunk_close(execution, false);
        }
        mc_world_light_execution_init(&execution->light, execution->execution, execution->code,
                                      execution->scope.site, execution->owned);
        mc_world_storage_status raw = MC_WORLD_STORAGE_OK;
        const bool completed = mc_world_runtime_height_in_execution(&execution->light, world, x, z,
                                                                    &height, &frame->light, &raw);
        if (raw != MC_WORLD_STORAGE_OK)
            frame->cause = frame->light.cause;
        if (!mc_world_mutation_chunk_close(execution, completed))
            return false;
    }
    if (height == local_height)
        return true;

    /* Each branch reloads d and reaches the same class's actual Sky identity
     * after the height comparison, before the six-coordinate World call. */
    mc_world_runtime *receiver = chunk->d;
    const bool raises = height > local_height;
    if (execution != NULL) {
        const unsigned int world_pc = raises ? 18u : 49u;
        frame->interval_bytecode = world_pc;
        if (!mc_world_mutation_chunk_capture(
                execution, receiver,
                mc_world_mutation_chunk_site(execution, MC_WORLD_MUTATION_CHUNK_INTERVAL,
                                             world_pc)))
            return false;
    }
    const mc_light_bounds bounds = {.min_x = x,
                                    .min_y = raises ? local_height : height,
                                    .min_z = z,
                                    .max_x = x,
                                    .max_y = raises ? height : local_height,
                                    .max_z = z};
    if (!mc_world_mutation_chunk_submit(execution, receiver, world, MC_LIGHT_SKY, &bounds,
                                        MC_WORLD_MUTATION_CHUNK_INTERVAL, &frame->interval_bytecode,
                                        raises ? 21u : 52u, raises ? 31u : 62u, &frame->light,
                                        &frame->cause))
        return false;
    /* A normal void return reaches o36/67 even when enqueue skipped. */
    mc_world_chunk_state(chunk)->dirty = true;
    return true;
}

static bool column(mc_world_chunk *chunk, int32_t x, int32_t z, mc_world_chunk_error *frame,
                   mc_world_mutation_chunk_execution *execution) {
    const uint8_t *heights = chunk->h;
    const int32_t index = mc_java_i32_shl(z, 4) | x;
    frame->column_bytecode = 3;
    if (heights == NULL || index < 0 || (size_t)index >= MC_CHUNK_HEIGHTMAP_BYTES) {
        frame->cause =
            native_error(MC_WORLD_STORAGE_UNSUPPORTED_STATE, "Chunk column height element");
        return false;
    }
    const int32_t local = (int32_t)heights[(size_t)index];
    const int32_t world_x = mc_java_i32_add(mc_java_i32_mul(chunk->state->x, 16), x);
    const int32_t world_z = mc_java_i32_add(mc_java_i32_mul(chunk->state->z, 16), z);
    return interval(chunk, mc_java_i32_sub(world_x, 1), world_z, local, 37, frame, execution) &&
           interval(chunk, mc_java_i32_add(world_x, 1), world_z, local, 48, frame, execution) &&
           interval(chunk, world_x, mc_java_i32_sub(world_z, 1), local, 59, frame, execution) &&
           interval(chunk, world_x, mc_java_i32_add(world_z, 1), local, 70, frame, execution);
}

bool mc_world_runtime_chunk_column(mc_world_chunk *chunk, int32_t x, int32_t z,
                                   mc_world_chunk_error *frame) {
    return column(chunk, x, z, frame, NULL);
}

bool mc_world_runtime_chunk_column_in_execution(mc_world_mutation_chunk_execution *execution,
                                                mc_world_chunk *chunk, int32_t x, int32_t z,
                                                mc_world_chunk_error *frame) {
    return column(chunk, x, z, frame, execution);
}

mc_world_storage_status mc_world_runtime_chunk_finish(mc_world_chunk *chunk,
                                                      mc_world_chunk_error *error) {
    mc_world_chunk_error frame = empty_error();
    if (chunk == NULL)
        return result(error, &frame,
                      native_error(MC_WORLD_STORAGE_INVALID_ARGUMENT, "Chunk finalizer owner"), 0);
    mc_world_runtime *world = chunk->d;
    mc_chunk_state *state = mc_world_chunk_state(chunk);
    if (world == NULL || world->construction.mode != MC_WORLD_RUNTIME_GAME ||
        world->construction.phase == MC_WORLD_RUNTIME_RETIRED || world->fields.w == NULL ||
        mc_world_store_generated_chunk(world->fields.w, state) != chunk)
        return result(error, &frame,
                      native_error(MC_WORLD_STORAGE_UNSUPPORTED_STATE, "Chunk finalizer binding"),
                      0);

    mc_world_storage_error cause = {0};
    mc_world_storage_status status = mc_world_runtime_call_enter(world, &cause);
    if (status != MC_WORLD_STORAGE_OK)
        return result(error, &frame, cause, 0);
    mc_world_store *store = world->fields.w;
    status = mc_world_store_lease_chunk(store, state, &cause);
    if (status != MC_WORLD_STORAGE_OK) {
        mc_world_runtime_call_leave(world);
        return result(error, &frame, cause, 0);
    }

    /* With ready Block statics, the local height and skylight pass only reads
     * and writes native arrays. Neighbor calls below can enter the World. */
    const int32_t *values = mc_registry_block_q_ready_array(mc_world_runtime_registry(world));
    const uint8_t *blocks = values == NULL ? NULL : chunk->data->blocks;
    if (blocks == NULL)
        values = NULL;

    int32_t minimum = 127;
    for (int32_t x = 0; x < 16; ++x) {
        for (int32_t z = 0; z < 16; ++z) {
            const size_t base = ((size_t)x << 11u) | ((size_t)z << 7u);
            int32_t height = 127;
            while (height > 0) {
                int32_t value;
                if (!opacity(chunk, world, values, blocks, base + (size_t)(height - 1), 39, 53, 58,
                             &value, &frame))
                    goto failed;
                if (value != 0)
                    break;
                --height;
            }
            uint8_t *heights = chunk->h;
            mc_world_runtime *current_world = chunk->d;
            heights[((size_t)z << 4u) | (size_t)x] = (uint8_t)height;
            if (height < minimum)
                minimum = height;

            /* h80 has already changed before current d91/t94/e97 is read. */
            mc_world_provider_fields dimension;
            frame.bytecode = 97;
            if (mc_world_provider_fields_get(current_world->fields.t, &dimension) !=
                MC_WORLD_PROVIDER_OK) {
                frame.cause = native_error(MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                           "Chunk finalizer current Dimension");
                goto failed;
            }
            if (!dimension.e) {
                int32_t light = 15, y = 127;
                do {
                    int32_t value;
                    if (!opacity(chunk, world, values, blocks, base + (size_t)y, 113, 125, 130,
                                 &value, &frame))
                        goto failed;
                    light = mc_java_i32_sub(light, value);
                    if (light > 0) {
                        const mc_world_chunk_nibble *sky = chunk->f;
                        frame.bytecode = 149;
                        if (sky == NULL ||
                            !mc_chunk_nibbles_set(sky->a, sky->length, x, y, z, light)) {
                            frame.cause = native_error(MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                                       "Chunk finalizer sky Nibble");
                            goto failed;
                        }
                    }
                    --y;
                } while (y > 0 && light > 0);
            }
        }
    }
    state->data->minimum_height = minimum; /* i179, after all local columns. */

    for (int32_t x = 0; x < 16; ++x) {
        for (int32_t z = 0; z < 16; ++z) {
            frame.bytecode = 201;
            if (!mc_world_runtime_chunk_column(chunk, x, z, &frame))
                goto failed;
        }
    }
    state->dirty = true; /* o218 only after all neighbor operations. */
    frame = empty_error();
    cause = native_error(MC_WORLD_STORAGE_OK, NULL);
    goto leave;

failed:
    cause = frame.cause;
    world->last_error = cause;
leave:
    /* These exact leases cannot be retired by synchronous callbacks. Keep
     * the first source failure and its entire frame through native cleanup. */
    (void)mc_world_store_release_chunk(store, state, NULL);
    mc_world_runtime_call_leave(world);
    return result(error, &frame, cause, frame.bytecode);
}
