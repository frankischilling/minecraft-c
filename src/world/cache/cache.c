#include "cache_internal.h"

#include "key_internal.h"

#include <string.h>

static bool metadata_valid(const mc_chunk_cache *cache) {
    return cache != NULL && cache->count <= cache->capacity &&
           cache->insertion_count <= cache->insertion_capacity &&
           (cache->capacity == 0 || cache->entries != NULL) &&
           (cache->insertion_capacity == 0 || cache->insertions != NULL);
}

static bool chunk_valid(const mc_chunk_state *chunk) {
    return chunk != NULL && (chunk->blank || chunk->data != NULL);
}

int32_t mc_chunk_cache_key(int32_t x, int32_t z) {
    const uint32_t ux = (uint32_t)x, uz = (uint32_t)z;
    const uint32_t bits = (ux & UINT32_C(0x80000000)) | ((ux & UINT32_C(0x7fff)) << 16u) |
                          ((uz >> 16u) & UINT32_C(0x8000)) | (uz & UINT32_C(0x7fff));
    int32_t key;
    memcpy(&key, &bits, sizeof(key));
    return key;
}

bool mc_chunk_cache_init(mc_chunk_cache *cache, mc_chunk_cache_entry *entries, size_t capacity,
                         mc_chunk_state **insertions, size_t insertion_capacity) {
    if (cache == NULL || (capacity > 0 && entries == NULL) ||
        (insertion_capacity > 0 && insertions == NULL)) {
        return false;
    }
    *cache = (mc_chunk_cache){entries, capacity, 0, insertions, insertion_capacity, 0};
    return true;
}

static bool compact_hashed_entries_valid(const mc_chunk_cache *cache) {
    /* Validate caller-mutable entries on every call. Store indices in bounded
     * scratch space so no allocation, cache mutation or stale validity flag is
     * needed. At most half the slots are occupied; all int keys remain valid. */
    uint16_t seen[1024] = {0};
    for (size_t i = 0; i < cache->count; ++i) {
        if (!chunk_valid(cache->entries[i].chunk))
            return false;
        size_t slot = mc_chunk_cache_hash_key(cache->entries[i].key) & 1023u;
        while (seen[slot] != 0u) {
            if (cache->entries[seen[slot] - 1u].key == cache->entries[i].key)
                return false;
            slot = (slot + 1u) & 1023u;
        }
        seen[slot] = (uint16_t)(i + 1u);
    }
    return true;
}

typedef enum compact_result { COMPACT_OUTSIDE, COMPACT_INVALID, COMPACT_VALID } compact_result;

static inline compact_result compact_entries(const mc_chunk_cache *cache) {
    /* A resident neighborhood usually fits near the first packed key.
     * Each key has two independent 16-bit coordinates. Modular offsets
     * also cover neighborhoods that cross either packed coordinate seam. */
    const uint32_t first = (uint32_t)cache->entries[0].key;
    const uint32_t origin_x = (first >> 16u) - 32u;
    const uint32_t origin_z = (first & UINT16_MAX) - 32u;
    uint64_t seen[64] = {0};
    for (size_t i = 0; i < cache->count; ++i) {
        const uint32_t key = (uint32_t)cache->entries[i].key;
        const uint32_t x = ((key >> 16u) - origin_x) & UINT16_MAX;
        const uint32_t z = (key - origin_z) & UINT16_MAX;
        if ((x | z) >= 64u)
            return COMPACT_OUTSIDE;
        const uint64_t bit = UINT64_C(1) << x;
        if ((seen[z] & bit) != 0 || !chunk_valid(cache->entries[i].chunk))
            return COMPACT_INVALID;
        seen[z] |= bit;
    }
    return COMPACT_VALID;
}

static bool compact_entries_valid(const mc_chunk_cache *cache) {
    const compact_result result = compact_entries(cache);
    return result == COMPACT_OUTSIDE ? compact_hashed_entries_valid(cache)
                                     : result == COMPACT_VALID;
}

/* Keep the fallback body separate from the blocked validator on supported
 * compilers. This layout variant leaves validation policy and work unchanged. */
#if defined(_MSC_VER)
#define MC_CACHE_VALIDATION_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define MC_CACHE_VALIDATION_NOINLINE __attribute__((noinline))
#else
#define MC_CACHE_VALIDATION_NOINLINE
#endif

static MC_CACHE_VALIDATION_NOINLINE bool pairwise_entries_valid(const mc_chunk_cache *cache) {
    for (size_t i = 0; i < cache->count; ++i) {
        if (!chunk_valid(cache->entries[i].chunk))
            return false;
        for (size_t j = 0; j < i; ++j) {
            if (cache->entries[i].key == cache->entries[j].key)
                return false;
        }
    }
    return true;
}

#undef MC_CACHE_VALIDATION_NOINLINE

/* Pure validation of live caller-owned entries. Each 512-entry batch owns
 * only local ordinal+1 words; no cache state or caller object is modified.
 * Passive future-key reads may be reordered; there are no Source callbacks. */
static bool blocked_entries_valid(const mc_chunk_cache *cache) {
    for (size_t begin = 0; begin < cache->count;) {
        uint16_t seen[1024] = {0};
        const size_t remaining = cache->count - begin;
        const size_t width = remaining > 512u ? 512u : remaining;
        const size_t end = begin + width; /* end <= count, without rounded-up overflow. */
        for (size_t i = begin; i < end; ++i) {
            if (!chunk_valid(cache->entries[i].chunk))
                return false;
            size_t slot = mc_chunk_cache_hash_key(cache->entries[i].key) & 1023u;
            size_t probes = 0;
            while (seen[slot] != 0u) {
                const size_t prior = begin + (size_t)(seen[slot] - 1u);
                if (cache->entries[prior].key == cache->entries[i].key)
                    return false;
                if (++probes >= 64u)
                    return pairwise_entries_valid(cache);
                slot = (slot + 1u) & 1023u;
            }
            seen[slot] = (uint16_t)(i - begin + 1u); /* 1..512, independent of count. */
        }
        for (size_t i = end; i < cache->count; ++i) {
            size_t slot = mc_chunk_cache_hash_key(cache->entries[i].key) & 1023u;
            size_t probes = 0;
            while (seen[slot] != 0u) {
                const size_t prior = begin + (size_t)(seen[slot] - 1u);
                if (cache->entries[prior].key == cache->entries[i].key)
                    return false;
                if (++probes >= 64u)
                    return pairwise_entries_valid(cache);
                slot = (slot + 1u) & 1023u;
            }
        }
        begin = end;
    }
    return true;
}

static bool large_entries_valid(const mc_chunk_cache *cache) {
    if (cache->count <= 64u * 64u) {
        const compact_result result = compact_entries(cache);
        if (result != COMPACT_OUTSIDE)
            return result == COMPACT_VALID;
    }
    return blocked_entries_valid(cache);
}

static bool insertion_chunks_valid(const mc_chunk_cache *cache) {
    for (size_t i = 0; i < cache->insertion_count; ++i) {
        if (!chunk_valid(cache->insertions[i]))
            return false;
    }
    return true;
}

bool mc_chunk_cache_validate(const mc_chunk_cache *cache) {
    if (!metadata_valid(cache))
        return false;
    if (cache->count > 8u && cache->count <= 512u) {
        if (!compact_entries_valid(cache))
            return false;
    } else if (cache->count > 512u) {
        if (!large_entries_valid(cache))
            return false;
    } else {
        for (size_t i = 0; i < cache->count; ++i) {
            if (!chunk_valid(cache->entries[i].chunk))
                return false;
            for (size_t j = 0; j < i; ++j) {
                if (cache->entries[i].key == cache->entries[j].key)
                    return false;
            }
        }
    }
    return insertion_chunks_valid(cache);
}

bool mc_chunk_cache_build_index(const mc_chunk_cache *cache, uint32_t *slots, size_t slot_count) {
    if (!metadata_valid(cache) || slots == NULL || slot_count < 2u ||
        (slot_count & (slot_count - 1u)) != 0 || slot_count > SIZE_MAX / sizeof(*slots) ||
        cache->count > slot_count / 2u || cache->count > UINT32_MAX)
        return false;

    const size_t mask = slot_count - 1u;
    memset(slots, 0, slot_count * sizeof(*slots));
    for (size_t i = 0; i < cache->count; ++i) {
        const mc_chunk_cache_entry *entry = &cache->entries[i];
        if (!chunk_valid(entry->chunk))
            return false;
        size_t slot = mc_chunk_cache_hash_key(entry->key) & mask;
        /* Only previously checked entries occupy slots, at most half the table. */
        while (slots[slot] != 0u) {
            if (cache->entries[slots[slot] - 1u].key == entry->key)
                return false;
            slot = (slot + 1u) & mask;
        }
        slots[slot] = (uint32_t)(i + 1u);
    }
    return insertion_chunks_valid(cache);
}

bool mc_chunk_cache_lookup(const mc_chunk_cache *cache, int32_t x, int32_t z,
                           mc_chunk_state **chunk) {
    if (!metadata_valid(cache) || chunk == NULL)
        return false;
    int32_t key = mc_chunk_cache_key(x, z);
    for (size_t i = 0; i < cache->count; ++i) {
        if (cache->entries[i].key == key) {
            *chunk = cache->entries[i].chunk;
            return true;
        }
    }
    return false;
}

bool mc_chunk_cache_contains(const mc_chunk_cache *cache, int32_t x, int32_t z) {
    mc_chunk_state *chunk;
    return mc_chunk_cache_lookup(cache, x, z, &chunk);
}

bool mc_chunk_cache_publish(mc_chunk_cache *cache, int32_t x, int32_t z, mc_chunk_state *chunk) {
    if (!mc_chunk_cache_validate(cache) || !chunk_valid(chunk) ||
        cache->insertion_count == cache->insertion_capacity) {
        return false;
    }
    int32_t key = mc_chunk_cache_key(x, z);
    size_t index = 0;
    while (index < cache->count && cache->entries[index].key != key)
        ++index;
    if (index == cache->count && cache->count == cache->capacity)
        return false;
    cache->entries[index] = (mc_chunk_cache_entry){key, chunk};
    if (index == cache->count)
        ++cache->count;
    cache->insertions[cache->insertion_count++] = chunk;
    return true;
}
