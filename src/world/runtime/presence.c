#include "presence_internal.h"

#include "chunk_provider_internal.h"
#include <stdint.h>

static inline int32_t chunk_coordinate(int32_t coordinate) {
    /* Bias into the unsigned range before dividing by the Chunk width. */
    return (int32_t)(((uint32_t)coordinate ^ UINT32_C(0x80000000)) >> 4u) + INT32_MIN / 16;
}

static mc_world_storage_status completed(bool value, bool *out, mc_world_presence_error *error) {
    *out = value;
    *error = (mc_world_presence_error){0};
    return MC_WORLD_STORAGE_OK;
}

mc_world_storage_status mc_world_runtime_region_present_held(mc_world_runtime *world, int32_t min_x,
                                                             int32_t min_y, int32_t min_z,
                                                             int32_t max_x, int32_t max_y,
                                                             int32_t max_z, bool *out,
                                                             mc_world_presence_error *error) {
    if (max_y < 0 || min_y >= 128)
        return completed(false, out, error);
    const int32_t first_x = chunk_coordinate(min_x), first_z = chunk_coordinate(min_z);
    const int32_t last_x = chunk_coordinate(max_x), last_z = chunk_coordinate(max_z);
    /* The inclusive loops are empty when either shifted range is reversed. */
    if (first_x > last_x || first_z > last_z)
        return completed(true, out, error);
    bool present;
    const mc_world_storage_status status = mc_world_runtime_chunk_rectangle_present(
        world, first_x, first_z, last_x, last_z, &present, &error->cause);
    if (status != MC_WORLD_STORAGE_OK) {
        error->bytecode = 69;
        error->provider_bytecode = 6;
        return status;
    }
    return completed(present, out, error);
}
