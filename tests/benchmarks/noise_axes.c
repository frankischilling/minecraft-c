/* Optional fixed-work noise and complete unpublished Overworld generation. */
#include "mc/world/generation/overworld.h"

#include "../../src/platform/time/nanotime.h"
#include "../../src/world/terrain/surface_internal.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

static mc_math_trig trig;
static mc_biome_memory memory;
static mc_biome_manager manager;
static mc_overworld_generator generator;
static mc_overworld_chunk result;
static uint8_t blocks[MC_CHUNK_BLOCKS];
static mc_chunk_cache_entry entries[8];
static mc_chunk_state *insertions[16];
static mc_light_region regions[4096];

static uint64_t hash_bytes(uint64_t hash, const void *data, size_t length) {
    const unsigned char *bytes = data;
    for (size_t i = 0; i < length; ++i) {
        hash = (hash ^ bytes[i]) * UINT64_C(1099511628211);
    }
    return hash;
}

static bool thread_cycles(uint64_t *cycles) {
#if defined(_WIN32)
    ULONG64 value;
    if (!QueryThreadCycleTime(GetCurrentThread(), &value))
        return false;
    *cycles = value;
#else
    *cycles = 0;
#endif
    return true;
}

static bool parse_iterations(const char *text, unsigned int *out) {
    unsigned int value = 0;
    if (*text == '\0')
        return false;
    for (const char *cursor = text; *cursor != '\0'; ++cursor) {
        if (*cursor < '0' || *cursor > '9' || value > 10000u)
            return false;
        value = value * 10u + (unsigned int)(*cursor - '0');
    }
    if (value == 0 || value > 100000u)
        return false;
    *out = value;
    return true;
}

int main(int argc, char **argv) {
    unsigned int iterations;
    if (argc != 3 || !parse_iterations(argv[2], &iterations) ||
        (strcmp(argv[1], "noise") != 0 && strcmp(argv[1], "terrain") != 0 &&
         strcmp(argv[1], "surface") != 0))
        return 2;
    const bool terrain = strcmp(argv[1], "terrain") == 0;
    const bool surface = strcmp(argv[1], "surface") == 0;
    mc_platform_nanotime clock;
    mc_chunk_cache cache;
    mc_light_queue queue;
    int32_t depth = 0;
    if (mc_platform_nanotime_init(&clock) != MC_PLATFORM_NANOTIME_OK || !mc_math_trig_init(&trig) ||
        mc_biome_memory_init(&memory, MC_BIOME_DEFAULT_ALLOCATION_BYTES) != MC_BIOME_OK ||
        mc_biome_manager_init(&manager, 23, &memory) != MC_BIOME_OK ||
        mc_overworld_generator_init(&generator, 23, &manager, &trig) != MC_OVERWORLD_GENERATOR_OK ||
        !mc_chunk_cache_init(&cache, entries, 8, insertions, 16) ||
        !mc_light_queue_init(&queue, regions, 4096))
        return 1;
    mc_world_lighting lighting = {&cache, &queue, &depth, false};
    mc_overworld_generator_materials materials;
    for (size_t i = 0; i < MC_OVERWORLD_GENERATOR_BIOME_MATERIALS; ++i)
        materials.by_biome[i] = (mc_terrain_surface_material){2, 3};
    materials.by_biome[MC_BIOME_DESERT - 1] = (mc_terrain_surface_material){12, 12};
    materials.by_biome[MC_BIOME_ICE_DESERT - 1] = (mc_terrain_surface_material){12, 12};
    int32_t opacity[256] = {0};
    for (size_t i = 1; i < 256; ++i)
        opacity[i] = 255;
    const mc_overworld_generation_resources resources = {&lighting, &materials, opacity,
                                                         256,       NULL,       NULL};
    const mc_noise_octaves noise = {generator.terrain.low_layers, 16};
    mc_noise_grid grid = {0, 0, 68, 5, 17, 5, 684.412, 684.412, 684.412};
    double output[MC_TERRAIN_OVERWORLD_DENSITY_VALUES];
    const size_t output_length =
        surface ? MC_TERRAIN_OVERWORLD_SURFACE_VALUES : MC_TERRAIN_OVERWORLD_DENSITY_VALUES;
    uint64_t hash = UINT64_C(1469598103934665603);
    uint64_t elapsed = 0;
    uint64_t cycles = 0;
    bool success = true;
    for (unsigned int i = 0; i < iterations; ++i) {
        const int32_t chunk_x = (int32_t)(i % 113u) - 56;
        const int32_t chunk_z = 17;
        grid.origin_x = (double)chunk_x * 4.0;
        int64_t start, finish;
        uint64_t first_cycles, last_cycles;
        if (!thread_cycles(&first_cycles) ||
            mc_platform_nanotime_sample(&clock, &start) != MC_PLATFORM_NANOTIME_OK) {
            success = false;
            break;
        }
        bool generated;
        if (terrain) {
            generated = mc_overworld_generator_generate(&generator, chunk_x, chunk_z, &resources,
                                                        &result, blocks, sizeof(blocks)) ==
                        MC_OVERWORLD_GENERATOR_OK;
        } else if (surface) {
            generated = mc_terrain_overworld_surface_channel(
                &generator.terrain, MC_TERRAIN_SURFACE_GRAVEL, chunk_x, chunk_z,
                (mc_terrain_double_span){output, output_length});
        } else {
            generated = mc_noise_octaves_fill(&noise, &grid, output, output_length);
        }
        if (mc_platform_nanotime_sample(&clock, &finish) != MC_PLATFORM_NANOTIME_OK ||
            !thread_cycles(&last_cycles) || !generated || finish < start ||
            (uint64_t)(finish - start) > UINT64_MAX - elapsed || last_cycles < first_cycles ||
            last_cycles - first_cycles > UINT64_MAX - cycles) {
            success = false;
            break;
        }
        elapsed += (uint64_t)(finish - start);
        cycles += last_cycles - first_cycles;
        if (terrain) {
            if (cache.count != 0 || queue.count != 0 || depth != 0 || !result.chunk.dirty ||
                result.chunk.terrain_populated || result.chunk.x != chunk_x ||
                result.chunk.z != chunk_z) {
                success = false;
                break;
            }
            hash = hash_bytes(hash, blocks, sizeof(blocks));
            hash = hash_bytes(hash, result.data.metadata, sizeof(result.data.metadata));
            hash = hash_bytes(hash, result.data.block_light, sizeof(result.data.block_light));
            hash = hash_bytes(hash, result.data.skylight, sizeof(result.data.skylight));
            hash = hash_bytes(hash, result.data.heightmap, sizeof(result.data.heightmap));
            hash = hash_bytes(hash, generator.density, sizeof(generator.density));
            hash = hash_bytes(hash, manager.a.data, manager.a.length * sizeof(double));
            hash = hash_bytes(hash, manager.b.data, manager.b.length * sizeof(double));
        } else {
            hash = hash_bytes(hash, output, output_length * sizeof(*output));
        }
    }
    const size_t live_bytes = memory.live_allocation_bytes;
    const uint64_t generator_state = generator.generator_random.state;
    const uint64_t cave_state = generator.cave_random.state;
    mc_overworld_generator_free(&generator);
    mc_biome_manager_free(&manager);
    if (!success || memory.live_allocation_bytes != 0)
        return 1;
    printf("{\"workload\":\"%s\",\"iterations\":%u,\"elapsed_ns\":%" PRIu64
           ",\"thread_cycles\":%" PRIu64 ",\"hash\":\"%016" PRIx64 "\",\"generator_state\":%" PRIu64
           ",\"cave_state\":%" PRIu64 ",\"live_bytes\":%zu}\n",
           argv[1], iterations, elapsed, cycles, hash, generator_state, cave_state, live_bytes);
    return fflush(stdout) == 0 ? 0 : 1;
}
