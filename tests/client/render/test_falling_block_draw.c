/* Genuine World/JU/GN/CV/NW owners, authored finite inputs, and a passive
 * DrawArrays observer that always delegates the actual GL draw. */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "client/display/display.h"
static bool falling_display_create(const char *, int, int, bool, mc_client_display **,
                                   mc_client_display_error *);
int mc_falling_draw_creature_fixture_main(int argc, char **argv);
#define MC_CREATURE_DRAW_MAIN mc_falling_draw_creature_fixture_main
#define MC_CREATURE_DISPLAY_CREATE falling_display_create
#include "../../../src/client/display/display.c"
#include "block/registry/registry_internal.h"
#include "client/render/blocks/internal.h"
#include "client/render/falling_draw_internal.h"
#include "test_creature_draw.c"
#include "world/dimension/world_provider_internal.h"

static bool falling_display_create(const char *title, int width, int height, bool hidden,
                                   mc_client_display **out, mc_client_display_error *error) {
    return create_display_profile(title, width, height, hidden, DISPLAY_FRAMEBUFFER_SDK_DEFAULT,
                                  out, error);
}

static const float falling_boxes[3][6] = {{0, 0, 0, 1, 1, 1},
                                          {.125f, .25f, .375f, .875f, .75f, .625f},
                                          {-.25f, -.5f, -.125f, 1.5f, 1.25f, 1.75f}};
static const double falling_positions[3][3] = {
    {8.75, 64.25, 8.5}, {-.25, 64.75, -.75}, {16.125, 65.125, -.125}};
static const double falling_render[3][3] = {
    {.125, -.5, 1.75}, {16777217.25, -16777217.75, -0.0}, {-3.125, 2.25, -4.5}};
static mc_client_tessellator *falling_nw;
static mc_client_gl_draw_arrays_fn falling_native_draw;
static uint32_t falling_batch[288];
static size_t falling_batches;
static FILE *falling_attributes;
static bool falling_batch_bad;

static void GLAPIENTRY falling_capture(GLenum mode, GLint first, GLsizei count) {
    if (falling_nw->fields.o != 288 || falling_nw->fields.h != 36 || mode != GL_TRIANGLES ||
        first != 0 || count != 36 || falling_batches != 0)
        falling_batch_bad = true;
    else
        memcpy(falling_batch, falling_nw->fields.g, sizeof(falling_batch));
    ++falling_batches;
    falling_native_draw(mode, first, count);
}

static const char *falling_bool(bool value) {
    return value ? "true" : "false";
}

static void falling_site(FILE *out, mc_client_graphics_site site) {
    if (site.class_name == NULL || site.method == NULL || site.descriptor == NULL || site.pc < 0)
        fputs("null", out);
    else
        fprintf(out, "[\"%s\",\"%s\",\"%s\",%d]", site.class_name, site.method, site.descriptor,
                site.pc);
}

static void falling_frames(FILE *out, const mc_cv_context *cv) {
    fputc('[', out);
    for (size_t i = 0; cv != NULL && i < cv->depth; ++i) {
        const mc_cv_frame *frame = &cv->frames[cv->depth - 1u - i];
        if (i)
            fputc(',', out);
        falling_site(out, (mc_client_graphics_site){frame->class_name, frame->method,
                                                    frame->descriptor, (int32_t)frame->pc});
    }
    fputc(']', out);
}

static void falling_cv(FILE *out, const mc_client_render_blocks *v) {
    fprintf(out,
            "{\"b\":%s,\"d\":%d,\"e\":%s,\"f\":%s,\"g\":%d,\"h\":%d,\"i\":%d,"
            "\"j\":%d,\"k\":%d,\"l\":%d,\"m\":%s,\"O\":%d",
            falling_bool(v->b), v->d, falling_bool(v->e), falling_bool(v->f), v->g, v->h, v->i,
            v->j, v->k, v->l, falling_bool(v->m), v->O);
    for (int i = 0; i < 27; ++i)
        fprintf(out, ",\"%c\":\"%08" PRIx32 "\"", i < 13 ? 'n' + i : 'A' + i - 13,
                mob_fbits(v->n_to_N[i]));
    for (int i = 0; i < 11; ++i)
        fprintf(out, ",\"%c\":\"%08" PRIx32 "\"", 'P' + i, mob_fbits(v->P_to_aa[i]));
    fprintf(out, ",\"aa\":\"%08" PRIx32 "\"", mob_fbits(v->P_to_aa[11]));
    for (int i = 0; i < 12; ++i)
        fprintf(out, ",\"a%c\":%s", 'b' + i, falling_bool(v->ab_to_am[i]));
    fputc('}', out);
}

static void falling_nw_json(FILE *out, const mc_client_nw_fields *v) {
    fprintf(out,
            "{\"A\":%d,\"B\":%d,\"h\":%d,\"i\":\"%016" PRIx64 "\",\"j\":\"%016" PRIx64
            "\",\"k\":%d,\"l\":%s,\"m\":%s,\"n\":%s,"
            "\"o\":%d,\"p\":%d,\"q\":%s,\"r\":%d,\"s\":\"%016" PRIx64 "\",\"t\":\"%016" PRIx64
            "\",\"u\":\"%016" PRIx64 "\",\"v\":%d,\"w\":%s,\"x\":%s,\"z\":%d}",
            v->A, v->B, v->h, mob_dbits(v->i), mob_dbits(v->j), v->k, falling_bool(v->l),
            falling_bool(v->m), falling_bool(v->n), v->o, v->p, falling_bool(v->q), v->r,
            mob_dbits(v->s), mob_dbits(v->t), mob_dbits(v->u), v->v, falling_bool(v->w),
            falling_bool(v->x), v->z);
}

/* The original observer calls glGetFloat(GL_CURRENT_COLOR), which commits staged
 * current attributes. Direct color arrays have a separate, explicitly unknown
 * native current-color result; retain that typed result instead of claiming a
 * known source attribute from the backing cache. */
static int falling_color_observe(mob_fixture *f, int index, bool after) {
    const mc_client_source_state *s = &f->display->source;
    float prior[4];
    memcpy(prior, s->color, sizeof(prior));
    float color[4] = {0};
    mc_client_display_error error = {0};
    const bool mesa =
        source_attribute_profile_for(f->display) == SOURCE_ATTRIBUTE_PROFILE_MESA_LLVMPIPE;
    const bool attempted = mesa || !after;
    const bool returned = attempted && mc_client_display_source_current_attribute(
                                           f->display, GL_CURRENT_COLOR, color, 4, &error);
    if (attempted && !returned)
        CHECK(mesa && after && falling_batches == 1 && !s->color_known &&
              error.status == MC_CLIENT_DISPLAY_UNSUPPORTED_GL && error.gl_error == 0 &&
              error.operation && !strcmp(error.operation, "source current attribute query") &&
              !strcmp(error.detail, "unspecified current attribute after prior array draw"));
    const mc_client_display_info *info = &f->display->info;
    fprintf(falling_attributes,
            "{\"schema\":\"GN_CURRENT_COLOR_OBSERVATION_V1\",\"case\":%d,\"phase\":\"%s\","
            "\"driver\":{\"vendor\":\"%s\",\"renderer\":\"%s\",\"version\":\"%s\",\"profile\":%u},"
            "\"completed_direct_batches\":%zu,\"attempted\":%s,\"returned\":%s,\"status\":%u,"
            "\"operation\":",
            index, after ? "after" : "before", info->vendor, info->renderer, info->version,
            (unsigned)s->attribute_profile, after ? falling_batches : 0u, falling_bool(attempted),
            falling_bool(returned), (unsigned)error.status);
    if (error.operation)
        fprintf(falling_attributes, "\"%s\"", error.operation);
    else
        fputs("null", falling_attributes);
    fprintf(falling_attributes, ",\"detail\":\"%s\",\"gl_error\":%u,\"known\":%s,\"prior\":[",
            error.detail, error.gl_error, falling_bool(s->color_known));
    for (size_t i = 0; i < 4; ++i)
        fprintf(falling_attributes, "%s\"%08" PRIx32 "\"", i ? "," : "", mob_fbits(prior[i]));
    fputs("],\"stored\":[", falling_attributes);
    for (size_t i = 0; i < 4; ++i)
        fprintf(falling_attributes, "%s\"%08" PRIx32 "\"", i ? "," : "", mob_fbits(s->color[i]));
    fputs("],\"values\":", falling_attributes);
    if (returned) {
        fputc('[', falling_attributes);
        for (size_t i = 0; i < 4; ++i)
            fprintf(falling_attributes, "%s\"%08" PRIx32 "\"", i ? "," : "", mob_fbits(color[i]));
        fputc(']', falling_attributes);
    } else
        fputs("null", falling_attributes);
    CHECK(fputs("}\n", falling_attributes) >= 0);
    return 0;
}

static int falling_state(mob_fixture *f, mc_client_render_blocks *cv, const mc_block *block,
                         bool present, size_t backing_length, int index, bool after) {
    FILE *out = f->output;
    fputs("{\"cv\":", out);
    falling_cv(out, cv);
    fputs(",\"nw\":", out);
    falling_nw_json(out, &falling_nw->fields);
    const mc_block_fields *v = &block->fields;
    const double bounds[] = {v->bs, v->bt, v->bu, v->bv, v->bw, v->bx};
    fputs(",\"bounds\":[", out);
    for (size_t i = 0; i < 6; ++i)
        fprintf(out, "%s\"%016" PRIx64 "\"", i ? "," : "", mob_dbits(bounds[i]));
    fputs("],\"words\":[", out);
    for (size_t i = 0; i < (backing_length < 288 ? backing_length : 288); ++i)
        fprintf(out, "%s\"%08" PRIx32 "\"", i ? "," : "", (uint32_t)falling_nw->fields.g[i]);
    fprintf(out, "],\"backing_length\":%zu,\"cv_present\":%s,\"gl\":{\"modelview\":[",
            backing_length, falling_bool(present));
    for (size_t i = 0; i < 16; ++i)
        fprintf(out, "%s\"%08" PRIx32 "\"", i ? "," : "",
                mob_fbits(f->display->source.modelview.column_major[i]));
    CHECK(falling_color_observe(f, index, after) == 0);
    GLint program = -1;
    glGetIntegerv(35725, &program);
    fprintf(out,
            "],\"matrix_mode\":%d,\"modelview_depth\":%zu,\"lighting\":%s,"
            "\"texture_enabled\":%s,\"color\":[",
            f->display->source.matrix_mode, f->display->source.depth + 1,
            falling_bool(f->display->source.lighting_enabled),
            falling_bool(f->display->source.texture_enabled));
    for (size_t i = 0; i < 4; ++i)
        fprintf(out, "%s\"%08" PRIx32 "\"", i ? "," : "", mob_fbits(f->display->source.color[i]));
    fprintf(out, "]},\"backend_shader\":%d}", program);
    return 0;
}

static int falling_lights(mob_fixture *f, const int p[20], int32_t xyz[3]) {
    CHECK(mc_world_provider_initialize_light_table(f->dimension, NULL) == MC_WORLD_PROVIDER_OK);
    for (size_t i = 0; i < 25; ++i) {
        memset(f->chunks[i]->data->blocks, 0, MC_CHUNK_BLOCKS);
        memset(f->chunks[i]->data->metadata, 0, MC_CHUNK_NIBBLE_BYTES);
        memset(f->chunks[i]->data->skylight, 0, MC_CHUNK_NIBBLE_BYTES);
        memset(f->chunks[i]->data->block_light, 0, MC_CHUNK_NIBBLE_BYTES);
    }
    const double *position = falling_positions[p[17]];
    for (size_t i = 0; i < 3; ++i)
        xyz[i] = mc_math_floor_double(position[i]);
    static const int off[7][3] = {{0, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1},
                                  {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}};
    static const int levels[3][7] = {
        {0, 0, 0, 0, 0, 0, 0}, {2, 3, 5, 7, 9, 11, 13}, {15, 0, 2, 4, 6, 8, 10}};
    for (size_t i = 0; i < 7; ++i) {
        int x = xyz[0] + off[i][0], y = xyz[1] + off[i][1], z = xyz[2] + off[i][2];
        mc_chunk_state *chunk = NULL;
        CHECK(mc_chunk_cache_lookup(f->provider.cache, x >> 4, z >> 4, &chunk) && chunk &&
              mc_chunk_nibbles_set(chunk->data->block_light, MC_CHUNK_NIBBLE_BYTES, x & 15, y,
                                   z & 15,
                                   levels[p[14] == 0   ? 0
                                          : p[14] == 2 ? 2
                                                       : 1][i]));
    }
    f->world->fields.f = 0;
    mc_world_provider_fields provider;
    CHECK(mc_world_provider_fields_get(f->dimension, &provider) == MC_WORLD_PROVIDER_OK);
    if (p[14] == 3 || p[14] == 4) {
        const uint32_t nan = UINT32_C(0x7fc12345);
        memcpy((float *)(void *)provider.f + (p[14] == 3 ? 3 : 2), &nan, sizeof(nan));
    }
    return 0;
}

static int falling_controls(mob_fixture *f, const char *profiles) {
    CHECK(mob_prepare(f) == 0);
    mc_client_managed_renderer *renderer = NULL;
    for (size_t i = 0; i < f->manager->allocated_renderers; ++i)
        if (!strcmp(f->manager->renderers[i]->source_class, "gn"))
            renderer = f->manager->renderers[i];
    CHECK(renderer && renderer->own_blocks);
    mc_client_graphics_error graphics;
    CHECK(mc_client_nw_active_use(f->runtime.graphics, (mc_client_graphics_site){0}, &falling_nw,
                                  &graphics));
    const int32_t *backing = falling_nw->fields.g;
    FILE *input = fopen(profiles, "rb");
    CHECK(input);
    int p[20], scanned, index = 0;
    while ((scanned = fscanf(input, "%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d", &p[0], &p[1], &p[2],
                             &p[3], &p[4], &p[5], &p[6], &p[7], &p[8], &p[9], &p[10], &p[11],
                             &p[12], &p[13], &p[14], &p[15], &p[16], &p[17], &p[18], &p[19])) ==
           20) {
        CHECK(p[0] == index && index < 24);
        /* Reflection replacement with a differently sized int[] is outside
         * this native representation. Case16 executes a separately labeled,
         * unpaired B=4 extent control over the genuine full backing. */
        int32_t xyz[3];
        CHECK(falling_lights(f, p, xyz) == 0);
        mc_entity *actor = NULL, *wrong = NULL;
        const double *pos = falling_positions[p[17]], *rp = falling_render[p[18]];
        CHECK(mc_falling_entity_allocate(f->runtime.services.entities, &actor, NULL) ==
                  MC_ENTITY_OK &&
              mc_falling_entity_construct(actor, p[3] ? NULL : f->world, pos[0], pos[1], pos[2],
                                          p[16] == 12 ? 256 : p[2], NULL) == MC_ENTITY_OK);
        if (p[16] == 11)
            CHECK(mc_item_entity_allocate(f->runtime.services.entities, &wrong, NULL) ==
                      MC_ENTITY_OK &&
                  mc_item_entity_construct_world(wrong, f->world, NULL) == MC_ENTITY_OK);
        const mc_block *view = NULL;
        CHECK(mc_registry_block_get(f->runtime.services.registry, p[2], &view, NULL) ==
                  MC_REGISTRY_OK &&
              view);
        mc_block *block = (mc_block *)(void *)view;
        const mc_block_fields original = block->fields;
        const float *box = falling_boxes[p[4]];
        mc_registry_block_bounds(block, box[0], box[1], box[2], box[3], box[4], box[5]);
        int32_t *emissions = f->runtime.services.registry->blocks.s;
        const int32_t emission = emissions[p[2]];
        emissions[p[2]] = p[15];
        mc_client_render_blocks *cv = renderer->own_blocks;
        cv->d = p[5];
        cv->e = p[6] != 0;
        cv->m = p[7] != 0;
        cv->g = p[8];
        cv->h = p[9];
        cv->i = p[10];
        cv->j = p[11];
        cv->k = p[12];
        cv->l = p[13];
        for (size_t i = 0; i < 27; ++i)
            cv->n_to_N[i] = (float)(i + 1) * .03125f;
        for (size_t i = 0; i < 12; ++i) {
            cv->P_to_aa[i] = (float)(i + 1) * .015625f;
            cv->ab_to_am[i] = (i & 1u) != 0;
        }
        for (size_t i = 0; i < 512; ++i)
            ((int32_t *)(void *)backing)[i] = (int32_t)UINT32_C(0x5a6b7c8d);
        falling_nw->fields.g = backing;
        const size_t extent = 2097152u;
        if (index == 16)
            falling_nw->fields.B = 4;
        /* Java's int-literal b(0,0,0) chooses the actual (FFF) normal overload. */
        CHECK(mc_client_nw_normal(falling_nw, 0, 0, 0, &graphics));
        if (p[16] == 3)
            CHECK(mc_client_nw_begin_quads(falling_nw, &graphics));
        if (p[16] == 13)
            f->runtime.services.registry->blocks.m[p[2]] = NULL;
        if (p[16] == 15)
            renderer->own_blocks = NULL;
        mc_client_render_engine *engine = f->manager->fields.e;
        if (p[16] == 16)
            f->manager->fields.e = NULL;
        mc_java_random_reseed(f->world->fields.r, 2468);
        mc_java_random_reseed(actor->random, 38);
        const mc_java_random world_random = *f->world->fields.r, actor_random = *actor->random;
        mc_client_display_error display_error;
        CHECK(mc_client_display_source_matrix_mode(f->display, GL_MODELVIEW, &display_error) &&
              mc_client_display_source_load_identity(f->display, &display_error) &&
              mc_client_display_source_color(f->display, .125f, .25f, .5f, .75f, &display_error) &&
              mc_client_display_source_lighting_enable(f->display, p[19] != 0, &display_error));
        fprintf(f->output, "{\"case\":%d,\"unpaired_native_extent_control\":%s,\"input\":[", index,
                falling_bool(index == 16));
        for (size_t i = 0; i < 20; ++i)
            fprintf(f->output, "%s%d", i ? "," : "", p[i]);
        fputs("],\"before\":", f->output);
        CHECK(falling_state(f, cv, block, renderer->own_blocks != NULL, extent, index, false) == 0);
        falling_batches = 0;
        falling_batch_bad = false;
        falling_native_draw = f->display->gl.DrawArrays;
        f->display->gl.DrawArrays = falling_capture;
        bool returned;
        const char *exception = "NONE";
        mc_cv_context direct = {.fields = cv,
                                .world = p[3] ? NULL : f->world,
                                .registry = f->runtime.services.registry,
                                .models = f->managers->models,
                                .graphics = f->runtime.graphics,
                                .display = f->display};
        if (p[1] == 0) {
            returned = mc_cv_falling_draw(&direct, p[16] == 1 ? NULL : block,
                                          p[3] ? NULL : f->world, xyz[0], xyz[1], xyz[2]);
            if (!returned)
                exception =
                    direct.exception_class ? direct.exception_class
                    : direct.failure.status == MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE
                        ? "java/lang/NullPointerException"
                    : direct.failure.graphics.status == MC_CLIENT_GRAPHICS_SOURCE_ILLEGAL_STATE
                        ? "java/lang/IllegalStateException"
                    : direct.failure.graphics.status == MC_CLIENT_GRAPHICS_ARRAY_INDEX
                        ? "java/lang/ArrayIndexOutOfBoundsException"
                        : "UNCLASSIFIED";
        } else {
            const mc_client_manager_draw_services services = {
                f->math, f->runtime.graphics, f->display, f->runtime.services.application_classes};
            CHECK(
                manager_draw_allocate(f->manager, &services, NULL, &f->call, f->draw_error) ==
                    MC_CLIENT_MANAGER_OK &&
                manager_draw_capture_actor(f->call, wrong ? wrong : actor, &f->call->owner_work) &&
                manager_draw_capture_renderer(f->call, renderer, &f->call->owner_work));
            returned =
                (p[1] == 1 ? mc_client_falling_draw_typed_entered : mc_client_falling_draw_entered)(
                    &f->call->scope, renderer,
                    p[16] == 10 ? NULL
                    : wrong     ? wrong
                                : actor,
                    rp[0], rp[1], rp[2], 13.25f, .375f,
                    (mc_client_graphics_site){"fixture", "falling", "()V", 0}, &f->call->living);
            if (!returned)
                exception = f->call->living.exception_class ? f->call->living.exception_class
                                                            : "UNCLASSIFIED";
        }
        f->display->gl.DrawArrays = falling_native_draw;
        CHECK(!memcmp(&world_random, f->world->fields.r, sizeof(world_random)) &&
              !memcmp(&actor_random, actor->random, sizeof(actor_random)));
        fputs(",\"randoms_unchanged\":true,\"gn_site\":", f->output);
        falling_site(f->output,
                     p[1] == 0 ? (mc_client_graphics_site){.pc = -1} : f->call->living.site);
        fputs(",\"gn_parent\":", f->output);
        falling_site(f->output,
                     p[1] == 0 ? (mc_client_graphics_site){.pc = -1} : f->call->living.parent);
        const mc_cv_context *observed =
            p[1] == 0 ? &direct
            : f->call->living.selected_child == MC_CLIENT_LIVING_DRAW_CHILD_INVENTORY_BLOCK
                ? f->call->living.detail.inventory
                : NULL;
        fputs(",\"cv_frames\":", f->output);
        falling_frames(f->output, observed);
        fputs(",\"graphics_site\":", f->output);
        falling_site(f->output, observed == NULL ? (mc_client_graphics_site){.pc = -1}
                                                 : observed->failure.graphics.site);
        fprintf(f->output,
                ",\"returned\":%s,\"exception\":\"%s\",\"after\":", falling_bool(returned),
                exception);
        CHECK(falling_state(f, cv, block, renderer->own_blocks != NULL, extent, index, true) == 0);
        fprintf(f->output, ",\"batches\":%zu,\"batch_bad\":%s,\"batch_words\":[", falling_batches,
                falling_bool(falling_batch_bad));
        for (size_t i = 0; i < (falling_batches ? 288u : 0u); ++i)
            fprintf(f->output, "%s\"%08" PRIx32 "\"", i ? "," : "", falling_batch[i]);
        const mc_client_source_state prefix = f->display->source;
        const mc_client_nw_fields nw_prefix = falling_nw->fields;
        int32_t words[288];
        memcpy(words, falling_nw->fields.g, (extent < 288 ? extent : 288) * sizeof(*words));
        CHECK(p[1] == 0 ? mc_cv_retire(&direct, NULL)
                        : mc_client_render_manager_draw_retire(&f->call, f->draw_error) ==
                              MC_CLIENT_MANAGER_OK);
        CHECK(
            !memcmp(&prefix, &f->display->source, sizeof(prefix)) &&
            !memcmp(&nw_prefix, &falling_nw->fields, sizeof(nw_prefix)) &&
            !memcmp(words, falling_nw->fields.g, (extent < 288 ? extent : 288) * sizeof(*words)) &&
            !falling_batch_bad);
        fputs("],\"retired_prefix_preserved\":true}\n", f->output);
        if (falling_nw->fields.w)
            CHECK(mc_client_nw_draw(falling_nw, f->display, &graphics));
        while (f->display->source.depth)
            CHECK(mc_client_display_source_pop(f->display, &display_error));
        falling_nw->fields.g = backing;
        falling_nw->fields.B = 2097152;
        f->runtime.services.registry->blocks.m[p[2]] = block;
        block->fields = original;
        emissions[p[2]] = emission;
        renderer->own_blocks = cv;
        f->manager->fields.e = engine;
        mc_entity_release(wrong);
        mc_entity_release(actor);
        ++index;
    }
    CHECK(scanned == EOF && !ferror(input) && fclose(input) == 0 && index == 24);
    return 0;
}

static int falling_dispatch(mob_fixture *f, const char *output_path) {
    mc_entity *actor = NULL;
    CHECK(mc_falling_entity_allocate(f->runtime.services.entities, &actor, NULL) == MC_ENTITY_OK &&
          mc_falling_entity_construct(actor, f->world, 8.75, 64.25, 8.5, 12, NULL) == MC_ENTITY_OK);
    const mc_client_manager_draw_services services = {f->math, f->runtime.graphics, f->display,
                                                      f->runtime.services.application_classes};
    const size_t holds = actor->holds;
    falling_batches = 0;
    falling_batch_bad = false;
    falling_native_draw = f->display->gl.DrawArrays;
    f->display->gl.DrawArrays = falling_capture;
    const mc_client_manager_status status = mc_client_render_manager_coordinates_draw_begin(
        f->manager, actor, .125, -.5, 1.75, 13.25f, .375f, &services, NULL, &f->call,
        f->draw_error);
    f->display->gl.DrawArrays = falling_native_draw;
    if (status != MC_CLIENT_MANAGER_OK)
        fprintf(stderr,
                "FALLING_DISPATCH_FAILURE status=%u site=%s.%s:%d child=%s:%d operation=%s\n",
                (unsigned)status, f->draw_error->site.class_name, f->draw_error->site.method,
                f->draw_error->site.pc, f->draw_error->child.class_name, f->draw_error->child.pc,
                f->draw_error->operation);
    CHECK(status == MC_CLIENT_MANAGER_OK && f->call && !falling_batch_bad && falling_batches == 1);
    mc_client_manager_draw_state state;
    CHECK(mc_client_render_manager_draw_inspect(f->call, &state) && state.returned &&
          state.primary_returned && state.post_draw_returned && state.renderer &&
          !strcmp(state.renderer->source_class, "gn") && state.living && state.living->returned &&
          state.living->source_pc == 83 && state.living->matrix_popped &&
          actor->holds == holds + 1);
    CHECK(mc_client_render_manager_draw_retire(&f->call, f->draw_error) == MC_CLIENT_MANAGER_OK &&
          !f->call && actor->holds == holds);
    mc_entity_release(actor);
    char path[8192];
    CHECK(snprintf(path, sizeof(path), "%s.dispatch.json", output_path) > 0);
    FILE *output = fopen(path, "wb");
    CHECK(output &&
          fputs("{\"ordinary_TH_dispatch\":true,\"actual_GN\":true,\"source_return_pc\":83,"
                "\"real_batches\":1,\"vertices\":36,\"words\":288,\"post_returned\":true,"
                "\"checked_retired\":true}\n",
                output) >= 0 &&
          fclose(output) == 0);
    return 0;
}

int main(int argc, char **argv) {
    CHECK(argc == 6);
    SDL_SetMainReady();
    mob_fixture *f = calloc(1, sizeof(*f));
    CHECK(f);
    f->output = fopen(argv[5], "wb");
    CHECK(f->output);
    char attributes_path[8192];
    CHECK(snprintf(attributes_path, sizeof(attributes_path), "%s.attributes.ndjson", argv[5]) > 0);
    falling_attributes = fopen(attributes_path, "wb");
    CHECK(falling_attributes);
    CHECK(mob_open(f, argv[1], argv[2], argv[3]) == 0);
    mc_java_system_output *system = NULL;
    mc_java_print_error print;
    mc_client_graphics_error graphics;
    CHECK(mc_java_system_output_allocate(&system, &print) == MC_JAVA_PRINT_OK &&
          mc_java_system_output_construct(system, &print) == MC_JAVA_PRINT_OK &&
          mc_client_nw_bind_system_output(f->runtime.graphics, system, &graphics));
    CHECK(falling_controls(f, argv[4]) == 0 && falling_dispatch(f, argv[5]) == 0);
    CHECK(mc_client_nw_bind_system_output(f->runtime.graphics, NULL, &graphics) &&
          mc_java_system_output_release(&system, &print) == MC_JAVA_PRINT_OK && mob_close(f) == 0);
    CHECK(!ferror(f->output) && fclose(f->output) == 0);
    CHECK(!ferror(falling_attributes) && fclose(falling_attributes) == 0);
    free(f);
    printf("Falling Block draw: %u checks;23 paired source calls;1 unpaired native extent control;"
           "checked terminal cleanup\n",
           checks);
    return 0;
}
