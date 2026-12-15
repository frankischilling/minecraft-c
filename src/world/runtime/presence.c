#include "presence_internal.h"

#include "../cache/key_internal.h"
#include "chunk_provider_state_internal.h"
#include "runtime_internal.h"
#include <stdint.h>

static inline bool presence_cache_valid(const mc_chunk_cache *cache) {
    return cache->count <= cache->capacity && cache->insertion_count <= cache->insertion_capacity &&
           (cache->capacity == 0 || cache->entries != NULL) &&
           (cache->insertion_capacity == 0 || cache->insertions != NULL);
}

/* The full index can prove absence only while its provider is outside mutation.
 * An unusable index slot leaves the caller's live map fallback available. */
static inline bool indexed_presence(const mc_source_owned_cache *owner, const mc_chunk_cache *cache,
                                    int32_t key, bool *out) {
    size_t slot = mc_chunk_cache_hash_key(key) & (owner->slots_count - 1);
    const uint32_t *const slots = (const uint32_t *)(const void *)(owner + 1);
    for (size_t inspected = 0; inspected < owner->slots_count; ++inspected) {
        const uint32_t word = slots[slot];
        if (word == 0) {
            *out = false;
            return true;
        }
        const size_t index = (size_t)word - 1;
        if (index >= cache->count)
            return false;
        if (cache->entries[index].key == key) {
            *out = true;
            return true;
        }
        slot = (slot + 1) & (owner->slots_count - 1);
    }
    return false;
}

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
    /* The depth-zero key index stays current throughout this callback-free scan. */
    const mc_chunk_provider *provider = world == NULL ? NULL : world->fields.v;
    const mc_chunk_cache *cache = provider == NULL ? NULL : &provider->cache;
    const mc_source_owned_cache *owner = provider == NULL ? NULL : provider->owned_cache;
    if (owner != NULL && owner->mutation_depth == 0 && mc_chunk_provider_cache_current(provider) &&
        presence_cache_valid(cache)) {
        for (int32_t x = first_x; x <= last_x; ++x) {
            for (int32_t z = first_z; z <= last_z; ++z) {
                bool present;
                if (!indexed_presence(owner, cache, mc_chunk_cache_key(x, z), &present))
                    present = mc_chunk_cache_contains(cache, x, z);
                if (!present)
                    return completed(false, out, error);
            }
        }
        return completed(true, out, error);
    }
    for (int32_t x = first_x; x <= last_x; ++x) {
        for (int32_t z = first_z; z <= last_z; ++z) {
            bool present;
            const mc_world_storage_status status =
                mc_world_runtime_chunk_provider_contains(world, x, z, &present, &error->cause);
            if (status != MC_WORLD_STORAGE_OK) {
                error->bytecode = 69;
                error->provider_bytecode = 6;
                return status;
            }
            if (!present)
                return completed(false, out, error);
        }
    }
    return completed(true, out, error);
}
