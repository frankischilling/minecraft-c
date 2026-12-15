#ifndef MC_WORLD_CACHE_INTERNAL_H
#define MC_WORLD_CACHE_INTERNAL_H

#include "mc/world/cache/cache.h"

/* Rebuild a private ordinal-plus-one table while validating the live entries.
 * Slots must be disjoint from the cache and hold at least twice its count.
 * Discard the table on failure. This never changes the supplied cache. */
bool mc_chunk_cache_build_index(const mc_chunk_cache *, uint32_t *slots, size_t slot_count);

#endif
