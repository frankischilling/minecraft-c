#ifndef MC_WORLD_RUNTIME_CHUNK_PROVIDER_STATE_INTERNAL_H
#define MC_WORLD_RUNTIME_CHUNK_PROVIDER_STATE_INTERNAL_H

#include "chunk_provider_internal.h"

typedef struct mc_source_owned_cache {
    mc_chunk_cache_entry *entries;
    mc_chunk_state **insertions;
    size_t capacity, insertion_capacity, count, insertion_count;
    size_t slots_count, mutation_depth;
    uint32_t recent_index;
} mc_source_owned_cache;

/* The one actual provider owner, shared only by its concrete method bodies. */
struct mc_chunk_provider {
    mc_chunk_provider_concrete_kind concrete_kind;
    mc_world_runtime *world;
    mc_chunk_acquire_policy policy;
    bool force_load;
    mc_world_store *store;
    mc_world_chunk_manager *biome;
    /* Native supplier hold for the current actual v's Registry arena. */
    mc_world_chunk_manager *v_owner;
    mc_biome_manager *manager;
    mc_overworld_generator generator;
    mc_chunk_provider_generation_fields generation;
    /* Actual nullable yf/pk.w. Each field owns one temperature-array hold. */
    mc_temperature_array *w;
    mc_temperature_owner *temperature_allocations;
    mc_temperature_limits temperature_limits;
    int32_t constructor_grid[MC_CHUNK_PROVIDER_GRID_WIDTH][MC_CHUNK_PROVIDER_GRID_WIDTH];
    mc_chunk_pending pending;
    mc_java_int_set *pending_history;
    mc_java_int_set_limits history_limits;
    int32_t *pending_keys;
    mc_chunk_cache cache;
    mc_chunk_cache_entry *entries;
    mc_chunk_state **insertions;
    struct mc_source_owned_cache *owned_cache;
    size_t owned_cache_bytes;
    uint64_t cache_hits, cache_misses, cache_generic_gets, cache_raw_exports, cache_rebuilds;
    mc_chunk_data *fallback_data;
    uint8_t *fallback_blocks;
    size_t max_chunks, direct_bytes, max_direct_bytes;
};

#endif
