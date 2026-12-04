#if defined(_MSC_VER)
#include <intrin.h>
#endif

enum {
    SOURCE_CACHE_SLOTS = 4096,
    SOURCE_CACHE_WAYS = 4,
    SOURCE_CACHE_GROUP_SIZE = 64,
    SOURCE_CACHE_GROUPS = SOURCE_CACHE_SLOTS / SOURCE_CACHE_GROUP_SIZE,
    SOURCE_CACHE_BYTES = 128 * 1024 * 1024,
    SOURCE_CACHE_REGULAR_FLAG = 2 * SOURCE_CACHE_SLOTS,
    SOURCE_CACHE_SLOT_MASK = SOURCE_CACHE_REGULAR_FLAG - 1,
    SOURCE_CACHE_VERTEX_BYTES = offsetof(mc_client_source_gpu_vertex, normal),
    SOURCE_CACHE_MIN_VERTICES = 6,
    SOURCE_CACHE_REGULAR_VERTICES = 18,
    SOURCE_CACHE_LARGE_VERTICES = 96
};

_Static_assert(SOURCE_CACHE_SLOTS % SOURCE_CACHE_GROUP_SIZE == 0 && SOURCE_CACHE_GROUPS <= 64,
               "one dirty bit per complete vertex cache group");
_Static_assert(SOURCE_CACHE_GROUP_SIZE % SOURCE_CACHE_WAYS == 0,
               "each vertex cache set is contained in one eviction group");
_Static_assert(SOURCE_CACHE_GROUP_SIZE <= 64, "one occupancy bit per slot in a group");
_Static_assert((SOURCE_CACHE_GROUPS & (SOURCE_CACHE_GROUPS - 1)) == 0,
               "the eviction tree has a power-of-two leaf count");
_Static_assert((SOURCE_CACHE_SLOTS & (SOURCE_CACHE_SLOTS - 1)) == 0 &&
                   (SOURCE_CACHE_REGULAR_FLAG | SOURCE_CACHE_SLOTS) <= UINT16_MAX,
               "a tree node holds a one-based slot and its buffer tier");

typedef struct source_cached_vertex_prefix {
    float position[3], uv[2], color[4];
} source_cached_vertex_prefix;

_Static_assert(sizeof(source_cached_vertex_prefix) == SOURCE_CACHE_VERTEX_BYTES &&
                   offsetof(source_cached_vertex_prefix, position) ==
                       offsetof(mc_client_source_gpu_vertex, position) &&
                   offsetof(source_cached_vertex_prefix, uv) ==
                       offsetof(mc_client_source_gpu_vertex, uv) &&
                   offsetof(source_cached_vertex_prefix, color) ==
                       offsetof(mc_client_source_gpu_vertex, color),
               "cached vertex prefix matches the shader's attribute layout");

typedef struct source_cached_vertices {
    /* Recorded draw bytes identify one immutable, committed command. */
    const uint8_t *data;
    uint64_t generation, upload_revision;
    mc_client_source_attribute_profile profile;
    float color[4], normal[3];
    size_t bytes;
    GLuint vao, vbo;
    bool layout_ready;
    mc_client_source_gpu_vertex last_vertex;
} source_cached_vertices;

struct source_vertex_cache {
    source_cached_vertices slots[SOURCE_CACHE_SLOTS];
    /* Rescanning a group reads its timestamps without loading draw data. */
    uint64_t ages[SOURCE_CACHE_SLOTS];
    uint16_t eviction_tree[2 * SOURCE_CACHE_GROUPS];
    uint64_t occupied[SOURCE_CACHE_GROUPS];
    size_t bytes, tiny_bytes;
    uint64_t sequence, dirty_groups, full_groups, upload_revision;
    uint64_t tiny_occupied[SOURCE_CACHE_GROUPS];
};

static size_t source_vertex_cache_first_bit(uint64_t bits) {
#if defined(_MSC_VER)
    unsigned long index;
    _BitScanForward64(&index, bits);
    return (size_t)index;
#else
    return (size_t)__builtin_ctzll(bits);
#endif
}

static size_t source_vertex_cache_index(const uint8_t *data) {
    uint64_t hash = (uintptr_t)data;
    hash ^= hash >> 33;
    hash *= UINT64_C(0xff51afd7ed558ccd);
    hash ^= hash >> 33;
    return (size_t)(hash & (SOURCE_CACHE_SLOTS / SOURCE_CACHE_WAYS - 1)) * SOURCE_CACHE_WAYS;
}

static size_t source_vertex_cache_tiny_charge(size_t bytes) {
    return bytes < SOURCE_CACHE_REGULAR_VERTICES * SOURCE_CACHE_VERTEX_BYTES ? bytes : 0;
}

static source_cached_vertices *source_vertex_cache_resident(source_vertex_cache *cache,
                                                            const uint8_t *data, uint32_t hint) {
    if (cache == NULL || hint == 0)
        return NULL;
    source_cached_vertices *entry = &cache->slots[hint - 1u];
    return entry->data == data ? entry : NULL;
}

static source_cached_vertices *source_vertex_cache_slot(mc_client_display *display,
                                                        const uint8_t *data, size_t bytes,
                                                        uint32_t hint) {
    if (display->source_cache == NULL)
        display->source_cache = calloc(1, sizeof(*display->source_cache));
    if (display->source_cache == NULL)
        return NULL;
    source_vertex_cache *cache = display->source_cache;
    source_cached_vertices *resident = source_vertex_cache_resident(cache, data, hint);
    if (resident != NULL)
        return resident;
    const size_t start = source_vertex_cache_index(data);
    source_cached_vertices *set = &cache->slots[start];

    const size_t regular = SOURCE_CACHE_REGULAR_VERTICES * SOURCE_CACHE_VERTEX_BYTES;
    const size_t large = SOURCE_CACHE_LARGE_VERTICES * SOURCE_CACHE_VERTEX_BYTES;
    const bool tiny = bytes < regular;
    const bool small = bytes < large;
    const size_t protected_bytes = tiny ? regular : large;
    const size_t free_bytes = SOURCE_CACHE_BYTES - cache->bytes;
    source_cached_vertices *replacement = NULL;
    source_cached_vertices *tiny_replacement = NULL;
    uint64_t replacement_age = 0, tiny_replacement_age = 0;
    /* Tiny batches use spare budget or replace a tiny slot. A regular batch
     * may also reclaim tiny storage when spare bytes run out. */
    for (size_t i = 0; i < SOURCE_CACHE_WAYS; ++i) {
        source_cached_vertices *entry = &set[i];
        if (small) {
            const size_t reclaimable =
                tiny ? 0 : cache->tiny_bytes - source_vertex_cache_tiny_charge(entry->bytes);
            if ((entry->data != NULL && entry->bytes >= protected_bytes) ||
                bytes > free_bytes + entry->bytes + reclaimable)
                continue;
        }
        const uint64_t age = cache->ages[start + i];
        if (!tiny && entry->data != NULL && entry->bytes < regular) {
            if (tiny_replacement == NULL || age < tiny_replacement_age) {
                tiny_replacement = entry;
                tiny_replacement_age = age;
            }
            continue;
        }
        if (replacement == NULL || age < replacement_age) {
            replacement = entry;
            replacement_age = age;
        }
    }
    /* A crowded set can use an unallocated slot while the new buffer fits. */
    const uint64_t groups_with_space =
        (UINT64_MAX >> (64 - SOURCE_CACHE_GROUPS)) & ~cache->full_groups;
    if ((replacement == NULL || replacement->data != NULL) && bytes <= free_bytes &&
        groups_with_space != 0) {
        const size_t group = source_vertex_cache_first_bit(groups_with_space);
        const uint64_t free_slots =
            (UINT64_MAX >> (64 - SOURCE_CACHE_GROUP_SIZE)) & ~cache->occupied[group];
        const size_t slot = source_vertex_cache_first_bit(free_slots);
        return &cache->slots[group * SOURCE_CACHE_GROUP_SIZE + slot];
    }
    if (tiny_replacement != NULL && (replacement == NULL || replacement->data != NULL))
        return tiny_replacement;
    return replacement;
}

static bool source_vertex_cache_matches(const source_cached_vertices *entry, const uint8_t *data,
                                        uint64_t generation,
                                        mc_client_source_attribute_profile profile,
                                        const float *color, const float *normal) {
    return entry->data == data && entry->generation == generation && entry->profile == profile &&
           (color == NULL || memcmp(entry->color, color, sizeof(entry->color)) == 0) &&
           (normal == NULL || memcmp(entry->normal, normal, sizeof(entry->normal)) == 0);
}

static void source_vertex_cache_bind(mc_client_display *display,
                                     const source_cached_vertices *entry) {
    display->gl.BindVertexArray(entry->vao);
    display->gl.BindBuffer(GL_ARRAY_BUFFER, entry->vbo);
}

static void source_vertex_cache_set_bytes(source_vertex_cache *cache, source_cached_vertices *entry,
                                          size_t bytes) {
    const size_t before = entry->bytes;
    const size_t previous_tiny = source_vertex_cache_tiny_charge(before);
    const size_t next_tiny = source_vertex_cache_tiny_charge(bytes);
    cache->bytes = cache->bytes - before + bytes;
    cache->tiny_bytes = cache->tiny_bytes - previous_tiny + next_tiny;
    entry->bytes = bytes;

    const size_t index = (size_t)(entry - cache->slots);
    const size_t group = index / SOURCE_CACHE_GROUP_SIZE;
    const uint64_t slot = UINT64_C(1) << (index % SOURCE_CACHE_GROUP_SIZE);
    const bool occupancy_changed = (before == 0) != (bytes == 0);
    const bool tiny_changed = (previous_tiny != 0) != (next_tiny != 0);
    if (occupancy_changed) {
        cache->occupied[group] ^= slot;
        const uint64_t group_bit = UINT64_C(1) << group;
        if (cache->occupied[group] == (UINT64_MAX >> (64 - SOURCE_CACHE_GROUP_SIZE)))
            cache->full_groups |= group_bit;
        else
            cache->full_groups &= ~group_bit;
    }
    if (tiny_changed)
        cache->tiny_occupied[group] ^= slot;
    if (occupancy_changed || tiny_changed)
        cache->dirty_groups |= UINT64_C(1) << group;
}

static void source_vertex_cache_touch(source_vertex_cache *cache, source_cached_vertices *entry) {
    const size_t index = (size_t)(entry - cache->slots);
    const uint64_t previous = cache->ages[index];
    const uint64_t now = ++cache->sequence;
    cache->ages[index] = now;
    const size_t group = index / SOURCE_CACHE_GROUP_SIZE;
    const uint64_t mask = UINT64_C(1) << group;
    /* A newer non-victim cannot change a clean group's oldest entry. */
    if ((cache->dirty_groups & mask) == 0 &&
        (now < previous ||
         (cache->eviction_tree[SOURCE_CACHE_GROUPS + group] & SOURCE_CACHE_SLOT_MASK) == index + 1))
        cache->dirty_groups |= mask;
}

static void source_vertex_cache_invalidate(mc_client_display *display, const uint8_t *data,
                                           uint32_t hint) {
    source_cached_vertices *entry = source_vertex_cache_resident(display->source_cache, data, hint);
    if (entry != NULL) {
        entry->data = NULL;
        const size_t index = hint - 1u;
        display->source_cache->ages[index] = 0;
        display->source_cache->dirty_groups |= UINT64_C(1) << (index / SOURCE_CACHE_GROUP_SIZE);
    }
}

/* Store the buffer tier with the one-based slot index. Zero is empty. */
static uint16_t source_vertex_cache_group_oldest(const source_vertex_cache *cache, size_t group,
                                                 const source_cached_vertices *excluded) {
    const size_t start = group * SOURCE_CACHE_GROUP_SIZE;
    uint64_t occupied = cache->occupied[group];
    if (excluded != NULL) {
        const size_t offset = (size_t)(excluded - (cache->slots + start));
        occupied &= ~(UINT64_C(1) << offset);
    }
    /* All eligible tiny slots precede regular slots. Each selected group
     * then compares ages alone, with the lowest slot winning ties. */
    const uint64_t tiny = occupied & cache->tiny_occupied[group];
    if (tiny != 0)
        occupied = tiny;

    if (occupied == 0)
        return 0;
    size_t oldest;
    uint64_t oldest_age;
    if (occupied == UINT64_MAX) {
        oldest = start;
        oldest_age = cache->ages[start];
        for (size_t i = start + 1; i < start + SOURCE_CACHE_GROUP_SIZE; ++i) {
            const uint64_t age = cache->ages[i];
            if (age < oldest_age) {
                oldest = i;
                oldest_age = age;
            }
        }
    } else {
        oldest = start + source_vertex_cache_first_bit(occupied);
        oldest_age = cache->ages[oldest];
        for (occupied &= occupied - 1; occupied != 0; occupied &= occupied - 1) {
            const size_t i = start + source_vertex_cache_first_bit(occupied);
            const uint64_t age = cache->ages[i];
            if (age < oldest_age) {
                oldest = i;
                oldest_age = age;
            }
        }
    }
    return (uint16_t)((oldest + 1) | (tiny == 0 ? SOURCE_CACHE_REGULAR_FLAG : 0));
}

static uint16_t source_vertex_cache_min(const source_vertex_cache *cache, uint16_t left,
                                        uint16_t right) {
    if (left == 0 || right == 0)
        return left | right;
    if (((left ^ right) & SOURCE_CACHE_REGULAR_FLAG) != 0)
        return right < left ? right : left;
    const size_t a = (left & SOURCE_CACHE_SLOT_MASK) - 1u;
    const size_t b = (right & SOURCE_CACHE_SLOT_MASK) - 1u;
    /* All slots from the left subtree precede those from the right. */
    return cache->ages[b] < cache->ages[a] ? right : left;
}

static void source_vertex_cache_refresh(source_vertex_cache *cache) {
    uint64_t dirty = cache->dirty_groups;
    uint64_t parents = 0;
    while (dirty != 0) {
        const size_t group = source_vertex_cache_first_bit(dirty);
        dirty &= dirty - 1;
        cache->eviction_tree[SOURCE_CACHE_GROUPS + group] =
            source_vertex_cache_group_oldest(cache, group, NULL);
        parents |= UINT64_C(1) << (group / 2);
    }
    /* Each dirty leaf contributes its parent once at each level. */
    for (size_t width = SOURCE_CACHE_GROUPS / 2; width != 0 && parents != 0; width /= 2) {
        dirty = parents;
        parents = 0;
        while (dirty != 0) {
            const size_t index = source_vertex_cache_first_bit(dirty);
            dirty &= dirty - 1;
            const size_t node = width + index;
            cache->eviction_tree[node] = source_vertex_cache_min(
                cache, cache->eviction_tree[2 * node], cache->eviction_tree[2 * node + 1]);
            parents |= UINT64_C(1) << (index / 2);
        }
    }
    cache->dirty_groups = 0;
}

static source_cached_vertices *source_vertex_cache_oldest(source_vertex_cache *cache,
                                                          const source_cached_vertices *excluded) {
    source_vertex_cache_refresh(cache);
    uint16_t oldest = cache->eviction_tree[1];
    if (oldest == 0)
        return NULL;
    source_cached_vertices *entry = &cache->slots[(oldest & SOURCE_CACHE_SLOT_MASK) - 1u];
    if (entry != excluded)
        return entry;

    /* Scan the excluded slot's group again, then combine its sibling
     * subtrees with lower indices breaking ties. The shared index stays intact. */
    const size_t group = (size_t)(excluded - cache->slots) / SOURCE_CACHE_GROUP_SIZE;
    oldest = source_vertex_cache_group_oldest(cache, group, excluded);
    for (size_t node = SOURCE_CACHE_GROUPS + group; node > 1; node /= 2) {
        const uint16_t sibling = cache->eviction_tree[node ^ 1u];
        oldest = (node & 1u) != 0 ? source_vertex_cache_min(cache, sibling, oldest)
                                  : source_vertex_cache_min(cache, oldest, sibling);
    }
    return oldest != 0 ? &cache->slots[(oldest & SOURCE_CACHE_SLOT_MASK) - 1u] : NULL;
}

static bool source_vertex_cache_make_room(mc_client_display *display,
                                          const source_cached_vertices *entry, size_t bytes,
                                          mc_client_display_error *error) {
    source_vertex_cache *cache = display->source_cache;
    while (bytes > SOURCE_CACHE_BYTES - (cache->bytes - entry->bytes)) {
        /* The incoming batch fits by itself, so other slots hold the excess. */
        source_cached_vertices *oldest = source_vertex_cache_oldest(cache, entry);
        oldest->data = NULL;
        display->gl.DeleteBuffers(1, &oldest->vbo);
        display->gl.DeleteVertexArrays(1, &oldest->vao);
        if (!gl_check(display, "evict source vertex cache storage", error))
            return false;
        source_vertex_cache_set_bytes(cache, oldest, 0);
        cache->ages[oldest - cache->slots] = 0;
        *oldest = (source_cached_vertices){0};
    }
    return true;
}

static mc_client_source_gpu_vertex source_vertex_cache_pack(mc_client_source_gpu_vertex *vertices,
                                                            size_t count) {
    /* Keep the complete final attributes for source-state publication. The
     * private conversion buffer can then be packed forward in place. */
    const mc_client_source_gpu_vertex last = vertices[count - 1u];
    uint8_t *packed = (uint8_t *)vertices;
    /* Once the gap between source and destination covers one packed vertex,
     * the remaining copies cannot overlap. */
    const size_t removed_bytes = sizeof(*vertices) - SOURCE_CACHE_VERTEX_BYTES;
    const size_t first_disjoint = (SOURCE_CACHE_VERTEX_BYTES + removed_bytes - 1) / removed_bytes;
    size_t i = 1;
    for (; i < count && i < first_disjoint; ++i)
        memmove(packed + i * SOURCE_CACHE_VERTEX_BYTES, &vertices[i], SOURCE_CACHE_VERTEX_BYTES);
    for (; i < count; ++i)
        memcpy(packed + i * SOURCE_CACHE_VERTEX_BYTES, &vertices[i], SOURCE_CACHE_VERTEX_BYTES);
    return last;
}

/* A supplied final vertex accompanies input already in the cached layout. */
static bool source_vertex_cache_upload(mc_client_display *display, source_cached_vertices *entry,
                                       mc_client_source_draw_command *draw, size_t bytes,
                                       mc_client_source_attribute_profile profile,
                                       const float *color, const float *normal, void *vertices,
                                       const mc_client_source_gpu_vertex *compact_last,
                                       mc_client_display_error *error) {
    entry->data = NULL;
    if (!source_vertex_cache_make_room(display, entry, bytes, error))
        return false;
    if (!entry->layout_ready) {
        if (entry->vao == 0)
            display->gl.GenVertexArrays(1, &entry->vao);
        if (entry->vbo == 0)
            display->gl.GenBuffers(1, &entry->vbo);
        if (!gl_check(display, "source vertex cache storage", error))
            return false;
        if (entry->vao == 0 || entry->vbo == 0)
            return fail(error, MC_CLIENT_DISPLAY_GL_ERROR, "source vertex cache storage",
                        "zero name", 0);
        source_vertex_cache_bind(display, entry);
        /* Cached draws are unlit. Their VAOs need only position, UV and color. */
        source_gpu_vertex_prefix_layout(display, SOURCE_CACHE_VERTEX_BYTES);
        if (!gl_check(display, "source vertex cache layout", error))
            return false;
        entry->layout_ready = true;
    } else {
        source_vertex_cache_bind(display, entry);
    }
    const mc_client_source_gpu_vertex last =
        compact_last != NULL ? *compact_last
                             : source_vertex_cache_pack(vertices, (size_t)draw->count);
    if (entry->bytes == bytes) {
        display->gl.BufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)bytes, vertices);
        if (!gl_check(display, "source VBO upload", error))
            return false;
    } else {
        display->gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)bytes, vertices, GL_STATIC_DRAW);
        if (!gl_check(display, "source VBO allocation/upload", error)) {
            display->source.vbo_capacity_uncertain = true;
            return false;
        }
        source_vertex_cache_set_bytes(display->source_cache, entry, bytes);
    }
    entry->data = draw->bytes;
    entry->generation = display->native_context_generation;
    if (display->source_cache->upload_revision != UINT64_MAX)
        ++display->source_cache->upload_revision;
    entry->upload_revision = display->source_cache->upload_revision;
    entry->profile = profile;
    entry->last_vertex = last;
    if (color != NULL)
        memcpy(entry->color, color, sizeof(entry->color));
    if (normal != NULL)
        memcpy(entry->normal, normal, sizeof(entry->normal));
    draw->cache_slot_hint = (uint32_t)(entry - display->source_cache->slots) + 1u;
    return true;
}

static void source_vertex_cache_retire(mc_client_display *display, bool *ok,
                                       mc_client_display_error *first) {
    if (display->source_cache == NULL)
        return;
    for (size_t i = 0; i < SOURCE_CACHE_SLOTS && !display->context_lost; ++i) {
        const source_cached_vertices *entry = &display->source_cache->slots[i];
        if (entry->vbo != 0) {
            display->gl.DeleteBuffers(1, &entry->vbo);
            cleanup_check(display, "delete source vertex cache VBO", ok, first);
        }
        if (!display->context_lost && entry->vao != 0) {
            display->gl.DeleteVertexArrays(1, &entry->vao);
            cleanup_check(display, "delete source vertex cache VAO", ok, first);
        }
    }
}
