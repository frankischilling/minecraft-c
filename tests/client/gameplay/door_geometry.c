#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

/* Genuine saved World, Registry and Chunk owners; earlier mains never run. */
#define MC_PICKING_BODY_MAIN_NAME mc_door_picking_fixture_main
int mc_door_picking_fixture_main(int argc, char **argv);
#include "../world/test_picking.c"
#undef main

#include "block/registry/registry_internal.h"
#include "client/render/blocks/internal.h"
#include "client/render/model_graph_internal.h"
#include "client/render_engine/internal.h"
#include "client/render_engine/nw.h"
#include "mc/core/java/java.h"
#include "world/chunk/object_state_internal.h"

#include <limits.h>
#include <xmmintrin.h>

static uint32_t door_float_bits(float value) {
    uint32_t result;
    memcpy(&result, &value, sizeof(result));
    return result;
}

static uint64_t door_double_bits(double value) {
    uint64_t result;
    memcpy(&result, &value, sizeof(result));
    return result;
}

static const char *door_bool(bool value) {
    return value ? "true" : "false";
}

/* Compare source fields and actual reference identities, not C padding. */
static bool door_cv_same(const mc_client_render_blocks *left,
                         const mc_client_render_blocks *right) {
    return left->c == right->c && left->d == right->d && left->e == right->e &&
           left->f == right->f && left->b == right->b && left->g == right->g &&
           left->h == right->h && left->i == right->i && left->j == right->j &&
           left->k == right->k && left->l == right->l && left->m == right->m &&
           left->O == right->O && memcmp(left->n_to_N, right->n_to_N, sizeof(left->n_to_N)) == 0 &&
           memcmp(left->P_to_aa, right->P_to_aa, sizeof(left->P_to_aa)) == 0 &&
           memcmp(left->ab_to_am, right->ab_to_am, sizeof(left->ab_to_am)) == 0;
}

static void door_cv_fields(const mc_client_render_blocks *fields) {
    for (size_t i = 13; i < 27; ++i)
        printf("%s%c=%08" PRIx32, i == 13 ? "" : ",", (int)('A' + i - 13),
               door_float_bits(fields->n_to_N[i]));
    printf(",O=%" PRId32, fields->O);
    for (size_t i = 0; i < 11; ++i)
        printf(",%c=%08" PRIx32, (int)('P' + i), door_float_bits(fields->P_to_aa[i]));
    printf(",aa=%08" PRIx32, door_float_bits(fields->P_to_aa[11]));
    for (size_t i = 0; i < 12; ++i)
        printf(",a%c=%s", (int)('b' + i), door_bool(fields->ab_to_am[i]));
    printf(",b=%s,d=%" PRId32 ",e=%s,f=%s,g=%" PRId32 ",h=%" PRId32 ",i=%" PRId32 ",j=%" PRId32
           ",k=%" PRId32 ",l=%" PRId32 ",m=%s",
           door_bool(fields->b), fields->d, door_bool(fields->e), door_bool(fields->f), fields->g,
           fields->h, fields->i, fields->j, fields->k, fields->l, door_bool(fields->m));
    for (size_t i = 0; i < 13; ++i)
        printf(",%c=%08" PRIx32, (int)('n' + i), door_float_bits(fields->n_to_N[i]));
}

static void door_nw_fields(const mc_client_nw_fields *fields) {
    printf("A=%" PRId32 ",B=%" PRId32 ",h=%" PRId32 ",i=%016" PRIx64 ",j=%016" PRIx64 ",k=%" PRId32
           ",l=%s,m=%s,n=%s,o=%" PRId32 ",p=%" PRId32 ",q=%s,r=%" PRId32 ",s=%016" PRIx64
           ",t=%016" PRIx64 ",u=%016" PRIx64 ",v=%" PRId32 ",w=%s,x=%s,z=%" PRId32,
           fields->A, fields->B, fields->h, door_double_bits(fields->i),
           door_double_bits(fields->j), fields->k, door_bool(fields->l), door_bool(fields->m),
           door_bool(fields->n), fields->o, fields->p, door_bool(fields->q), fields->r,
           door_double_bits(fields->s), door_double_bits(fields->t), door_double_bits(fields->u),
           fields->v, door_bool(fields->w), door_bool(fields->x), fields->z);
}

static void door_bounds(const mc_block_fields *fields) {
    const double box[6] = {fields->bs, fields->bt, fields->bu, fields->bv, fields->bw, fields->bx};
    for (size_t i = 0; i < 6; ++i)
        printf("%s%016" PRIx64, i == 0 ? "" : ",", door_double_bits(box[i]));
}

typedef struct door_buffer_snapshot {
    mc_client_direct_byte_buffer bytes;
    mc_client_direct_int_buffer ints;
    mc_client_direct_float_buffer floats;
} door_buffer_snapshot;

static bool door_buffers_capture(const mc_client_nw_fields *fields, door_buffer_snapshot *out) {
    CHECK(fields->d != NULL && fields->e != NULL && fields->f != NULL && fields->y == NULL);
    out->bytes = *fields->d;
    out->ints = *fields->e;
    out->floats = *fields->f;
    CHECK(out->ints.bytes == fields->d && out->floats.bytes == fields->d &&
          out->bytes.data != NULL && out->bytes.position == 0 &&
          out->bytes.limit == out->bytes.capacity && out->bytes.capacity == 8388608 &&
          out->ints.position == 0 && out->ints.limit == out->ints.capacity &&
          out->ints.capacity == 2097152 && out->floats.position == 0 &&
          out->floats.limit == out->floats.capacity && out->floats.capacity == 2097152);
    return true;
}

static bool door_buffers_same(const mc_client_nw_fields *fields,
                              const door_buffer_snapshot *before) {
    CHECK(
        fields->d != NULL && fields->e != NULL && fields->f != NULL && fields->y == NULL &&
        fields->d->position == before->bytes.position && fields->d->limit == before->bytes.limit &&
        fields->d->capacity == before->bytes.capacity && fields->d->data == before->bytes.data &&
        fields->e->position == before->ints.position && fields->e->limit == before->ints.limit &&
        fields->e->capacity == before->ints.capacity && fields->e->bytes == before->ints.bytes &&
        fields->f->position == before->floats.position &&
        fields->f->limit == before->floats.limit &&
        fields->f->capacity == before->floats.capacity && fields->f->bytes == before->floats.bytes);
    return true;
}

static bool door_prepare(picking_fixture *f, int32_t id, int32_t metadata, int32_t light) {
    for (size_t i = 0; i < 4; ++i) {
        memset(f->chunks[i]->data->blocks, 0, MC_CHUNK_BLOCKS);
        memset(f->chunks[i]->data->metadata, 0, MC_CHUNK_NIBBLE_BYTES);
        memset(f->chunks[i]->data->skylight, 0, MC_CHUNK_NIBBLE_BYTES);
        memset(f->chunks[i]->data->block_light, 0, MC_CHUNK_NIBBLE_BYTES);
    }
    mc_chunk_state *chunk = f->chunks[0];
    for (int dx = -1; dx <= 1; ++dx)
        for (int dy = -1; dy <= 1; ++dy)
            for (int dz = -1; dz <= 1; ++dz) {
                CHECK(mc_chunk_nibbles_set(chunk->data->skylight, MC_CHUNK_NIBBLE_BYTES, 8 + dx,
                                           64 + dy, 8 + dz, light == 1 ? 15 : 0));
                CHECK(mc_chunk_nibbles_set(chunk->data->block_light, MC_CHUNK_NIBBLE_BYTES, 8 + dx,
                                           64 + dy, 8 + dz, light == 2 ? 15 : 0));
            }
    if (light == 3) {
        static const int off[7][3] = {{0, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1},
                                      {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}};
        for (int k = 0; k < 7; ++k)
            CHECK(mc_chunk_nibbles_set(chunk->data->block_light, MC_CHUNK_NIBBLE_BYTES,
                                       8 + off[k][0], 64 + off[k][1], 8 + off[k][2], k * 2 + 1));
    }
    chunk->data->blocks[(8u << 11u) | (8u << 7u) | 64u] = (uint8_t)id;
    CHECK(mc_chunk_nibbles_set(chunk->data->metadata, MC_CHUNK_NIBBLE_BYTES, 8, 64, 8, metadata));
    return true;
}

static bool door_controls(picking_fixture *f, const char *profiles) {
    static const float boxes[3][6] = {{0, 0, 0, 1, 1, 1},
                                      {.125f, .25f, .375f, .875f, .75f, .625f},
                                      {-.25f, -.5f, -.125f, 1.5f, 1.25f, 1.75f}};
    mc_client_chunk_cache *cache = NULL;
    mc_client_chunk_cache_error cache_error;
    const size_t bindings = f->base.world->persistent_bindings;
    CHECK(mc_client_chunk_cache_create(f->base.world, 0, 0, 0, 31, 127, 31, &cache, &cache_error) ==
          MC_CLIENT_CHUNK_CACHE_OK);
    mc_client_model_error model_error;
    CHECK(mc_client_render_blocks_active_use(f->models, &model_error));
    mc_client_tessellator *nw = NULL;
    mc_client_graphics_error graphics;
    CHECK(mc_client_nw_active_use(f->graphics,
                                  (mc_client_graphics_site){"fixture", "door", "()V", 0}, &nw,
                                  &graphics) &&
          mc_client_nw_begin_quads(nw, &graphics));
    f->base.world->fields.f = 3;
    mc_client_nw_state initial;
    CHECK(mc_client_nw_inspect(f->graphics, &initial) && initial.static_b && !initial.static_c &&
          initial.fields.B == 2097152 && initial.fields.o == 0 && initial.fields.g != NULL);
    const size_t capacity = (size_t)initial.fields.B;
    int32_t *prior = malloc(capacity * sizeof(*prior));
    CHECK(prior != NULL);
    FILE *input = fopen(profiles, "rb");
    CHECK(input != NULL);
    char name[128];
    int p[8], scanned;
    unsigned index = 0;
    while ((scanned = fscanf(input, "%127s%d%d%d%d%d%d%d%d", name, &p[0], &p[1], &p[2], &p[3],
                             &p[4], &p[5], &p[6], &p[7])) == 9) {
        CHECK(index < 40 && (p[0] == 64 || p[0] == 71) && p[1] >= 0 && p[1] < 16 && p[2] >= 0 &&
              p[2] <= 1 && p[3] >= 0 && p[3] <= 1 && p[6] >= 0 && p[6] < 3 && p[7] >= 0 &&
              p[7] <= 3);
        const mc_block *view = NULL;
        mc_block_render_description description;
        CHECK(mc_registry_block_get(f->base.registry, p[0], &view, NULL) == MC_REGISTRY_OK &&
              view != NULL && view->kind == MC_BLOCK_DOOR &&
              view->fields.bm == (p[0] == 64 ? 97 : 98) &&
              mc_block_render_describe(view, &description) == MC_REGISTRY_OK &&
              description.type == 7 && description.pass == 0);
        mc_block *block = (mc_block *)(void *)view;
        const mc_block_fields original = block->fields;
        int32_t *const emissions = f->base.registry->blocks.s;
        CHECK(emissions != NULL && emissions[p[0]] == 0);
        emissions[p[0]] = p[5];
        CHECK(door_prepare(f, p[0], p[1], p[7]) &&
              mc_client_nw_translation(nw, -8, -64, -8, &graphics));
        const float *box = boxes[p[6]];
        mc_registry_block_bounds(block, box[0], box[1], box[2], box[3], box[4], box[5]);
        mc_client_render_blocks fields = {0};
        mc_client_render_blocks_construct_fields(&fields, cache, true);
        fields.m = true;
        fields.f = true;
        fields.d = p[4];
        fields.e = p[3] != 0;
        for (size_t i = 0; i < 27; ++i)
            fields.n_to_N[i] = (float)(i + 1) * .03125f;
        for (size_t i = 0; i < 12; ++i) {
            fields.P_to_aa[i] = (float)(i + 1) * .015625f;
            fields.ab_to_am[i] = (i & 1u) != 0;
        }
        mc_client_render_blocks expected = fields;
        expected.e = false;
        mc_client_nw_state before, after;
        door_buffer_snapshot buffers;
        CHECK(mc_client_nw_inspect(f->graphics, &before) &&
              door_buffers_capture(&before.fields, &buffers));
        memcpy(prior, before.fields.g, capacity * sizeof(*prior));
        f->base.world_classes->chunk_a = false;
        mc_cv_context context = {.fields = &fields,
                                 .cache = cache,
                                 .registry = f->base.registry,
                                 .models = f->models,
                                 .graphics = f->graphics,
                                 .application = f->app};
        bool rendered = false;
        if (p[2])
            CHECK(mc_cv_push(&context, "p", "(Luu;III)Z"));
        bool completed = p[2] ? mc_cv_door(&context, block, 8, 64, 8, &rendered)
                              : mc_cv_render(&context, block, 8, 64, 8, &rendered);
        if (!completed)
            fprintf(stderr, "DOOR_FAILURE index=%u status=%d operation=%s pc=%u depth=%zu\n", index,
                    (int)context.failure.status, context.failure.operation, context.source_pc,
                    context.depth);
        CHECK(completed && rendered && !context.failed &&
              context.source_pc == (p[2] ? 693u : 180u) && context.depth == (p[2] ? 1u : 0u) &&
              context.last_store_pc == 688 && door_cv_same(&fields, &expected));
        CHECK(mc_client_nw_inspect(f->graphics, &after) && after.fields.g == before.fields.g &&
              after.fields.d == before.fields.d && after.fields.e == before.fields.e &&
              after.fields.f == before.fields.f && door_buffers_same(&after.fields, &buffers) &&
              after.fields.o == before.fields.o + 288 && after.fields.h == before.fields.h + 36 &&
              after.fields.p == before.fields.p + 24);
        CHECK(memcmp(prior, after.fields.g, (size_t)before.fields.o * sizeof(*prior)) == 0 &&
              memcmp(prior + after.fields.o, after.fields.g + after.fields.o,
                     (capacity - (size_t)after.fields.o) * sizeof(*prior)) == 0);
        CHECK(emissions == f->base.registry->blocks.s && emissions[p[0]] == p[5]);
        printf("DOOR\t%u\t%s\t%d\t%d\t%d\ttrue\t", index, name, p[0], p[1], p[2]);
        door_bounds(&block->fields);
        putchar('\t');
        door_cv_fields(&fields);
        putchar('\t');
        door_nw_fields(&before.fields);
        putchar('\t');
        door_nw_fields(&after.fields);
        putchar('\t');
        for (int32_t i = before.fields.o; i < after.fields.o; ++i)
            printf("%s%08" PRIx32, i == before.fields.o ? "" : ",", (uint32_t)after.fields.g[i]);
        CHECK(putchar('\n') != EOF && fflush(stdout) == 0);
        block->fields = original;
        emissions[p[0]] = 0;
        ++index;
    }
    CHECK(scanned == EOF && !ferror(input) && fclose(input) == 0 && index == 40);
    free(prior);
    CHECK(mc_client_nw_translation(nw, 0, 0, 0, &graphics) &&
          mc_client_chunk_cache_retire(&cache, &cache_error) == MC_CLIENT_CHUNK_CACHE_OK &&
          cache == NULL && f->base.world->persistent_bindings == bindings);
    return true;
}

int main(int argc, char **argv) {
    if (argc != 4)
        return 2;
    picking_fixture *f = calloc(1, sizeof(*f));
    if (f == NULL || !picking_open(f, argv[1]) || !picking_case_open(f, argv[2]) ||
        !door_controls(f, argv[3]) || !picking_case_close(f) || !picking_close(f))
        return 1;
    free(f);
    printf("Source Door geometry: %u checks; 40 genuine World/NW calls and cleanup\n", checks);
    return 0;
}
