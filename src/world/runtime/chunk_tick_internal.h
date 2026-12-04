#ifndef MC_WORLD_RUNTIME_CHUNK_TICK_INTERNAL_H
#define MC_WORLD_RUNTIME_CHUNK_TICK_INTERNAL_H

#include "../chunk/object_state_internal.h"
#include "mc/world/chunk/references.h"
#include "mc/world/runtime/chunk_tick.h"

#include <string.h>

struct mc_world_chunk_tick_capture {
    mc_world_chunk_tick_state state;
    mc_world_chunk_tick_error failure;
    mc_world_chunk *object;
    mc_chunk_references references;
};

static inline mc_world_storage_status
mc_world_chunk_tick_read_admit(mc_world_chunk_tick_capture *c,
                               mc_world_chunk_tick_operation operation, const int32_t *out,
                               const char **message) {
    if (c == NULL || out == NULL) {
        *message = "Captured Chunk read arguments";
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    }
    if (c->state.active) {
        *message = "Captured Chunk active read";
        return MC_WORLD_STORAGE_BUSY;
    }
    if (!c->state.ready || !c->state.world_held || !c->state.chunk_held) {
        *message = "Captured Chunk incomplete ownership";
        return MC_WORLD_STORAGE_UNSUPPORTED_STATE;
    }
    if (c->state.reads == SIZE_MAX) {
        *message = "Captured Chunk native read counter";
        return MC_WORLD_STORAGE_LIMIT;
    }
    c->state.active = true;
    c->state.operation = operation;
    ++c->state.reads;
    return MC_WORLD_STORAGE_OK;
}

static inline int32_t mc_world_chunk_tick_packed(int32_t x, int32_t y, int32_t z) {
    const uint32_t bits = ((uint32_t)x << 11u) | ((uint32_t)z << 7u) | (uint32_t)y;
    int32_t index;
    memcpy(&index, &bits, sizeof(index));
    return index;
}

typedef enum mc_world_chunk_tick_byte_read_status {
    MC_WORLD_CHUNK_TICK_BYTE_READ_OK,
    MC_WORLD_CHUNK_TICK_BYTE_READ_DATA,
    MC_WORLD_CHUNK_TICK_BYTE_READ_NULL,
    MC_WORLD_CHUNK_TICK_BYTE_READ_INDEX
} mc_world_chunk_tick_byte_read_status;

/* One actual data/array/index/read body for virtual and raw callers. */
static inline mc_world_chunk_tick_byte_read_status
mc_world_chunk_tick_read_bytes(mc_world_chunk_tick_capture *c, int32_t x, int32_t y, int32_t z,
                               int32_t *value, int32_t *index) {
    mc_chunk_data *data = c->state.blank ? c->state.captured->data : c->object->data;
    if (data == NULL)
        return MC_WORLD_CHUNK_TICK_BYTE_READ_DATA;
    /* Read the actual b reference before computing the source packed index.
     * A Java NULL array fails at baload, after that index computation. */
    const uint8_t *array = data->blocks;
    *index = mc_world_chunk_tick_packed(x, y, z);
    if (array == NULL)
        return MC_WORLD_CHUNK_TICK_BYTE_READ_NULL;
    if (*index < 0 || (size_t)*index >= data->blocks_capacity)
        return MC_WORLD_CHUNK_TICK_BYTE_READ_INDEX;
    *value = (int32_t)array[(size_t)*index];
    return MC_WORLD_CHUNK_TICK_BYTE_READ_OK;
}

/* Complete diagnostic construction remains outside the inline success path. */
mc_world_storage_status mc_world_chunk_tick_raw_diagnostic(
    mc_world_chunk_tick_capture *, bool entered, mc_world_storage_status, const char *message,
    const char *exception, int32_t pc, int32_t index, mc_world_chunk_tick_error *error);

/* MSVC retains a call for plain inline in the scheduler's sampling loop. */
#ifdef _MSC_VER
#define MC_CHUNK_TICK_INLINE __forceinline
#else
#define MC_CHUNK_TICK_INLINE inline
#endif

static inline void mc_world_chunk_tick_raw_return(mc_world_chunk_tick_capture *c, int32_t index) {
    c->state.site = (mc_world_chunk_tick_site){"fd", "n", "()V", 948};
    c->state.child = (mc_world_chunk_tick_site){0};
    c->state.packed_index = c->state.array_index = index;
    c->state.active = false;
}

static MC_CHUNK_TICK_INLINE mc_world_storage_status
mc_world_chunk_tick_raw_read(mc_world_chunk_tick_capture *c, int32_t x, int32_t y, int32_t z,
                             int32_t *out, mc_world_chunk_tick_error *error, bool success_error) {
    const char *message = NULL;
    const mc_world_storage_status admission =
        mc_world_chunk_tick_read_admit(c, MC_WORLD_CHUNK_TICK_RAW_BLOCK, out, &message);
    if (admission != MC_WORLD_STORAGE_OK)
        return mc_world_chunk_tick_raw_diagnostic(c, false, admission, message, NULL, -1, 0, error);
    int32_t value, index = 0;
    const mc_world_chunk_tick_byte_read_status status =
        mc_world_chunk_tick_read_bytes(c, x, y, z, &value, &index);
    if (status == MC_WORLD_CHUNK_TICK_BYTE_READ_DATA)
        return mc_world_chunk_tick_raw_diagnostic(c, true, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                                  "Captured Chunk native data owner", NULL, 927, 0,
                                                  error);
    if (status == MC_WORLD_CHUNK_TICK_BYTE_READ_NULL)
        return mc_world_chunk_tick_raw_diagnostic(
            c, true, MC_WORLD_STORAGE_UNSUPPORTED_STATE, "Captured Chunk null block byte array",
            "java/lang/NullPointerException", 944, index, error);
    if (status == MC_WORLD_CHUNK_TICK_BYTE_READ_INDEX)
        return mc_world_chunk_tick_raw_diagnostic(
            c, true, MC_WORLD_STORAGE_UNSUPPORTED_STATE, "Captured Chunk block byte index",
            "java/lang/ArrayIndexOutOfBoundsException", 944, index, error);
    *out = value;
    if (success_error)
        return mc_world_chunk_tick_raw_diagnostic(c, true, MC_WORLD_STORAGE_OK, NULL, NULL, 948,
                                                  index, error);
    mc_world_chunk_tick_raw_return(c, index);
    return MC_WORLD_STORAGE_OK;
}

/* Same exclusive, live, disjoint arguments and checked raw read as the public
 * accessor. Every call reloads the actual current data/blocks array and preserves
 * admission, source index/NULL failures, capture cursor/read counts and holds.
 * On success only the caller error is untouched. A nonnull error receives the
 * complete diagnostic on failure. Pre-admission rejection preserves the capture;
 * an entered read failure latches its failure and World error as the public API.
 * No array cache, Blank virtual shortcut, repair or callback is supplied. */
static MC_CHUNK_TICK_INLINE mc_world_storage_status
mc_world_chunk_tick_raw_block_failure(mc_world_chunk_tick_capture *c, int32_t x, int32_t y,
                                      int32_t z, int32_t *out, mc_world_chunk_tick_error *error) {
    return mc_world_chunk_tick_raw_read(c, x, y, z, out, error, false);
}

#undef MC_CHUNK_TICK_INLINE

#endif
