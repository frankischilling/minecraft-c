#define MC_WORLD_QUERIES_ENTRY unused_query_benchmark_main
#include "world_queries.c"
#undef MC_WORLD_QUERIES_ENTRY
#include "client/render_engine/internal.h"
#include "client/world/render_global_access.h"
#include "client/world/render_global_internal.h"
#include "client/world/source_chunk_renderer_internal.h"
#include "mc/world/runtime/propagation.h"

static bool cycles_read(uint64_t *value) {
#ifdef _WIN32
    ULONG64 cycles;
    if (!QueryThreadCycleTime(GetCurrentThread(), &cycles))
        return false;
    *value = cycles;
#else
    *value = 0;
#endif
    return true;
}

typedef struct changed_observer {
    size_t calls;
    uint64_t trace;
} changed_observer;

static mc_world_storage_status changed_cell(void *context, mc_world_runtime *world, int32_t x,
                                            int32_t y, int32_t z, mc_world_storage_error *error) {
    (void)world;
    changed_observer *o = context;
    ++o->calls;
    o->trace = (o->trace ^ (uint32_t)x) * UINT64_C(1099511628211);
    o->trace = (o->trace ^ (uint32_t)y) * UINT64_C(1099511628211);
    o->trace = (o->trace ^ (uint32_t)z) * UINT64_C(1099511628211);
    *error = (mc_world_storage_error){0};
    return MC_WORLD_STORAGE_OK;
}

static int clear_light_work(mc_world_runtime *world, mc_world_light_operation_error *error) {
    bool more = true;
    for (size_t i = 0; more && i < 64; ++i)
        VERIFY(mc_world_runtime_light_drain(world, SIZE_MAX, &more, error) == MC_WORLD_STORAGE_OK);
    VERIFY(!more);
    return 0;
}

static uint64_t plane_hash(source_save_fixture *s) {
    uint64_t hash = UINT64_C(1469598103934665603);
    for (size_t i = 0; i < mc_world_store_chunk_count(s->game.stores[0]); ++i) {
        mc_chunk_state *chunk = NULL;
        if (mc_world_store_chunk_at(s->game.stores[0], i, &chunk, NULL) != MC_WORLD_STORAGE_OK ||
            chunk == NULL || chunk->data == NULL)
            return 0;
        hash = (hash ^ (uint32_t)chunk->x) * UINT64_C(1099511628211);
        hash = (hash ^ (uint32_t)chunk->z) * UINT64_C(1099511628211);
        const unsigned char *planes[] = {chunk->data->blocks, chunk->data->metadata,
                                         chunk->data->skylight, chunk->data->block_light,
                                         chunk->data->heightmap};
        const size_t lengths[] = {MC_CHUNK_BLOCKS, MC_CHUNK_NIBBLE_BYTES, MC_CHUNK_NIBBLE_BYTES,
                                  MC_CHUNK_NIBBLE_BYTES, 256};
        for (size_t p = 0; p < 5; ++p)
            for (size_t b = 0; b < lengths[p]; ++b)
                hash = (hash ^ planes[p][b]) * UINT64_C(1099511628211);
    }
    return hash;
}

int main(int argc, char **argv) {
    const bool z_edge = argc == 3 && strcmp(argv[2], "z-edge") == 0;
    const bool mixed_edges = argc == 3 && strcmp(argv[2], "mixed-edges") == 0;
    VERIFY(argc == 2 || z_edge || mixed_edges);
    source_save_fixture *s = calloc(1, sizeof(*s));
    VERIFY(s != NULL && ss_setup(s, argv[1]) == 0 && bench_open(s) == 0);
    mc_world_runtime *world = s->game.worlds[0];
    for (int32_t x = -1; x <= 1; ++x)
        for (int32_t z = -1; z <= 1; ++z) {
            mc_chunk_state *chunk = NULL;
            VERIFY(mc_world_runtime_get_detailed(world, x, z, &chunk, NULL) ==
                       MC_CHUNK_ACQUIRE_OK &&
                   chunk != NULL && chunk->active && !chunk->blank);
        }
    mc_world_light_operation_error *error = calloc(1, sizeof(*error));
    mc_client_render_global_error *render_error = calloc(1, sizeof(*render_error));
    const mc_world_light_type *sky = NULL;
    VERIFY(error != NULL && render_error != NULL &&
           mc_world_runtime_light_type_get(world->classes, MC_LIGHT_SKY, &sky, NULL) ==
               MC_WORLD_STORAGE_OK &&
           clear_light_work(world, error) == 0);
    mc_client_render_engine_classes *classes = NULL;
    mc_client_render_global *owner = NULL;
    VERIFY(mc_client_render_engine_classes_create(NULL, &classes) == MC_CLIENT_RENDER_ENGINE_OK &&
           mc_client_render_global_allocate(classes, NULL, &owner, render_error) ==
               MC_CLIENT_RENDER_GLOBAL_OK &&
           mc_render_global_access_create(owner, &owner->access, render_error) ==
               MC_CLIENT_RENDER_GLOBAL_OK);
    const size_t sections = 26u * 8u * 26u;
    mc_client_source_dk *chunks = calloc(sections, sizeof(*chunks));
    mc_client_source_dk **grid = calloc(sections, sizeof(*grid));
    VERIFY(chunks != NULL && grid != NULL);
    for (size_t i = 0; i < sections; ++i) {
        chunks[i].owner = owner;
        chunks[i].fields.u = true;
        grid[i] = &chunks[i];
    }
    owner->fields.p = owner->fields.r = 26;
    owner->fields.q = 8;
    owner->fields.o = grid;
    owner->o_length = sections;
    VERIFY(mc_render_global_access_source_add(owner->access, world, render_error) ==
           MC_CLIENT_RENDER_GLOBAL_OK);
    changed_observer observation = {0};
    mc_world_access *observer = NULL;
    const mc_world_access_callbacks callbacks = {.cell = changed_cell};
    VERIFY(mc_world_access_create(&callbacks, &observation, &observer, NULL) ==
               MC_WORLD_STORAGE_OK &&
           mc_world_runtime_add_world_access(world, observer, NULL) == MC_WORLD_STORAGE_OK);
    const mc_light_bounds edges[] = {
        z_edge ? (mc_light_bounds){0, 16, 15, 7, 111, 16}
               : (mc_light_bounds){15, 16, 0, 16, 111, mixed_edges ? 3 : 7},
        {4, 16, 15, 7, 111, 16},
    };
    const size_t edge_count = mixed_edges ? 2 : 1;
    for (unsigned int sample = 0; sample < 7; ++sample) {
        VERIFY(clear_light_work(world, error) == 0);
        for (size_t i = 0; i < edge_count; ++i) {
            const mc_light_bounds bounds = edges[i];
            for (int32_t x = bounds.min_x; x <= bounds.max_x; ++x)
                for (int32_t z = bounds.min_z; z <= bounds.max_z; ++z)
                    for (int32_t y = bounds.min_y; y <= bounds.max_y; ++y)
                        VERIFY(mc_world_runtime_saved_light_set(world, sky, x, y, z, 0, error) ==
                               MC_WORLD_STORAGE_OK);
        }
        const uint64_t before_hash = plane_hash(s);
        observation = (changed_observer){.trace = UINT64_C(1469598103934665603)};
        unsigned char random[sizeof(*world->fields.r)];
        memcpy(random, world->fields.r, sizeof(random));
        const uint64_t unique = atomic_load(&s->game.profile->uniquifier);
        const size_t bindings = world->persistent_bindings;
        mc_chunk_provider_cache_observation before, after;
        VERIFY(mc_chunk_provider_cache_observe(world->fields.v, &before) && before.owned &&
               before.raw_exports == 0);
        mc_light_submit_result submitted;
        for (size_t i = 0; i < edge_count; ++i)
            VERIFY(mc_world_runtime_light_submit(world, sky, &edges[i], false, &submitted, NULL) ==
                   MC_WORLD_STORAGE_OK);
        uint64_t first, last, hz, last_hz;
        uint64_t first_cycles, last_cycles;
        bool more = false;
        VERIFY(cycles_read(&first_cycles) && bench_clock(&first, &hz));
        const mc_world_storage_status status =
            mc_world_runtime_light_drain(world, SIZE_MAX, &more, error);
        VERIFY(bench_clock(&last, &last_hz) && cycles_read(&last_cycles));
        VERIFY(status == MC_WORLD_STORAGE_OK && last >= first && hz == last_hz &&
               observation.calls == 1536 && world->fields.M == 0 && world->active_calls == 0 &&
               world->persistent_bindings == bindings &&
               memcmp(random, world->fields.r, sizeof(random)) == 0 &&
               atomic_load(&s->game.profile->uniquifier) == unique &&
               mc_chunk_provider_cache_observe(world->fields.v, &after) && after.owned &&
               after.raw_exports == 0 && after.misses == before.misses &&
               after.map_count == before.map_count && after.generic_gets == before.generic_gets);
        mc_render_global_access_state bridge;
        VERIFY(mc_render_global_access_inspect(owner->access, &bridge) &&
               bridge.active_callbacks == 0 && bridge.retained_failures == 0 &&
               bridge.registrations == 1);
        printf("{\"sample\":%u,\"elapsed_ns\":%.0f,\"thread_cycles\":%" PRIu64
               ",\"callbacks\":%zu,\"trace\":\"%016" PRIx64 "\",\"before_planes\":\"%016" PRIx64
               "\",\"after_planes\":\"%016" PRIx64 "\",\"gets\":%" PRIu64 ",\"more\":%d}\n",
               sample, (double)(last - first) * 1e9 / (double)hz,
               (uint64_t)(last_cycles - first_cycles), observation.calls, observation.trace,
               before_hash, plane_hash(s), after.hits - before.hits, (int)more);
    }
    bool removed = false;
    VERIFY(mc_world_runtime_remove_world_access(world, observer, &removed, NULL) ==
               MC_WORLD_STORAGE_OK &&
           removed && mc_world_access_free(observer, NULL) == MC_WORLD_STORAGE_OK &&
           mc_render_global_access_source_remove(owner->access, world, render_error) ==
               MC_CLIENT_RENDER_GLOBAL_OK &&
           mc_render_global_access_retire(&owner->access, render_error) ==
               MC_CLIENT_RENDER_GLOBAL_OK);
    owner->fields.o = NULL;
    owner->o_length = 0;
    owner->fields.p = owner->fields.q = owner->fields.r = 0;
    free(grid);
    free(chunks);
    VERIFY(mc_client_render_global_release(&owner, render_error) == MC_CLIENT_RENDER_GLOBAL_OK &&
           mc_client_render_engine_classes_release(classes) == MC_CLIENT_RENDER_ENGINE_OK &&
           clear_light_work(world, error) == 0 && bench_stop(s) == 0 && ss_finish(s) == 0);
    free(error);
    free(render_error);
    free(s);
    return 0;
}
