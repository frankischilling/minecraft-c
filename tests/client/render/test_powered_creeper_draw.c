/* Genuine M/GV/IL owners and an authored charged Creeper. The Display hooks
 * observe native draws and then dispatch the same function unchanged. */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "client/display/display.h"
static bool powered_framebuffer_create(const char *, int, int, bool, mc_client_display **,
                                       mc_client_display_error *);
int mc_powered_creeper_fixture_main(int argc, char **argv);
#define MC_CREATURE_DRAW_MAIN mc_powered_creeper_fixture_main
#define MC_CREATURE_DISPLAY_CREATE powered_framebuffer_create
#include "../../../src/client/display/display.c"
#include "entity/player/tick_math_internal.h"
#include "entity/watcher_payload_internal.h"
#include "test_creature_draw.c"

static bool powered_framebuffer_create(const char *title, int width, int height, bool hidden,
                                       mc_client_display **out, mc_client_display_error *error) {
    return create_display_profile(title, width, height, hidden, DISPLAY_FRAMEBUFFER_SDK_DEFAULT,
                                  out, error);
}

typedef void(GLAPIENTRY *powered_uniform_fn)(GLuint, GLint, GLfloat *);
static powered_uniform_fn powered_uniform;
static mc_client_gl_draw_arrays_fn powered_native_draw;
static mc_client_display *powered_display;
static unsigned int powered_batches;
static float powered_shift;
static bool powered_bad;
typedef void(GLAPIENTRY *powered_blend_fn)(GLenum, GLenum);
static powered_blend_fn powered_native_blend;
static bool powered_poison;

static void GLAPIENTRY powered_blend(GLenum source, GLenum destination) {
    powered_native_blend(source, destination);
    if (powered_poison && source == GL_ONE && destination == GL_ONE) {
        powered_poison = false;
        _mm_setcsr(0x9fc0u);
    }
}

static void GLAPIENTRY powered_draw(GLenum mode, GLint first, GLsizei count) {
    mc_client_source_state *s = &powered_display->source;
    if (s->texture_matrix_active) {
        ++powered_batches;
        float uniform[16];
        powered_uniform(s->program, s->texture_matrix_uniform, uniform);
        GLint source = 0, destination = 0;
        powered_display->gl.GetIntegerv(GL_BLEND_SRC_RGB, &source);
        powered_display->gl.GetIntegerv(GL_BLEND_DST_RGB, &destination);
        powered_bad |= mode != GL_TRIANGLES || count != 6 || s->matrix_mode != GL_MODELVIEW ||
                       s->lighting_enabled || !s->requested_blend_enabled || source != GL_ONE ||
                       destination != GL_ONE ||
                       s->texture_matrix.column_major[12] != powered_shift ||
                       s->texture_matrix.column_major[13] != powered_shift ||
                       memcmp(uniform, s->texture_matrix.column_major, sizeof(uniform)) != 0;
    }
    powered_native_draw(mode, first, count);
}

static mc_entity_watch_record *powered_record(mc_entity *actor) {
    for (mc_entity_watch_node *node = actor->watcher->map->head; node; node = node->next)
        if (node->key == 17)
            return node->record;
    return NULL;
}

static int powered_case(mob_fixture *f, unsigned int index, uint8_t *pixels) {
    const bool charged = index == 1 || index == 2;
    CHECK(mob_select(f, 11) == 0 && mob_frame(f, 11) == 0);
    mc_entity_watch_record *record = powered_record(f->actor);
    CHECK(record && record->payload_kind == MC_ENTITY_WATCH_PAYLOAD_BYTE);
    record->byte_value = charged ? 1 : 0;
    f->actor->base.bt = index == 2 ? 42 : 17;
    const uint64_t own = f->actor->random->state, camera = f->camera->random->state,
                   world = f->world->fields.r->state,
                   shared = f->runtime.services.profile->math->state;
    const mc_client_manager_draw_services services = {f->math, f->runtime.graphics, f->display,
                                                      f->runtime.services.application_classes};
    powered_shift = at_fmul(at_fadd((float)f->actor->base.bt, .375f), .01f);
    powered_batches = 0;
    powered_bad = false;
    powered_native_draw = f->display->gl.DrawArrays;
    powered_display = f->display;
    f->display->gl.DrawArrays = powered_draw;
    const mc_client_manager_status result = mc_client_render_manager_draw_begin(
        f->manager, f->actor, .375f, &services, NULL, &f->call, f->draw_error);
    f->display->gl.DrawArrays = powered_native_draw;
    if (result != MC_CLIENT_MANAGER_OK)
        fprintf(stderr, "Charged Creeper %u: %s.%s:%d %s\n", index, f->draw_error->site.class_name,
                f->draw_error->site.method, f->draw_error->site.pc, f->draw_error->operation);
    CHECK(result == MC_CLIENT_MANAGER_OK && f->call && !powered_bad &&
          powered_batches == (charged ? 36u : 0u));
    mc_client_manager_draw_state state;
    CHECK(mc_client_render_manager_draw_inspect(f->call, &state) && state.returned &&
          state.living && state.living->returned && state.post_draw_returned);
    const mc_client_living_draw_state *s = state.living;
    for (size_t pass = 0; pass < 4; ++pass)
        CHECK(s->powered_returned[pass] && s->powered[pass] == charged && s->pass_attempted[pass] &&
              s->pass_result[pass] == (charged && pass == 1) &&
              s->pass_render_returned[pass] == (charged && pass == 1));
    CHECK(s->creeper_powered_age_read == charged);
    if (charged)
        CHECK(s->creeper_powered_age == at_fadd((float)f->actor->base.bt, .375f) &&
              s->pass_render[1].model == f->renderer->own_model &&
              f->renderer->secondary == f->renderer->own_model && s->pass_render[1].returned &&
              s->pass_render[1].part_calls == 6 && s->pass_render[1].part_returns == 6 &&
              s->pass_render[1].compiled_parts == (index == 1 ? 6u : 0u));
    const mc_client_modelview identity = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
    CHECK(f->display->source.matrix_mode == GL_MODELVIEW && f->display->source.texture_depth == 0 &&
          !f->display->source.texture_matrix_active &&
          memcmp(&f->display->source.texture_matrix, &identity, sizeof(identity)) == 0);
    CHECK(f->actor->random->state == own && f->camera->random->state == camera &&
          f->world->fields.r->state == world &&
          f->runtime.services.profile->math->state == shared && record->byte_value == charged);
    mc_client_capture capture = {0};
    CHECK(mc_client_display_capture_rgba(f->display, &capture, NULL) && capture.width == 256 &&
          capture.height == 256 && capture.stride == 256u * 4u);
    memcpy(pixels, capture.pixels, 256u * 256u * 4u);
    mc_client_capture_free(&capture);
    uint32_t gl_error = UINT32_MAX;
    CHECK(mc_client_display_source_get_error(f->display, &gl_error, NULL) && gl_error == 0);
    CHECK(mc_client_render_manager_draw_retire(&f->call, f->draw_error) == MC_CLIENT_MANAGER_OK &&
          f->call == NULL);
    fprintf(f->output,
            "{\"case\":%u,\"charged\":%s,\"batches\":%u,\"shift\":\"%08" PRIx32
            "\",\"returned\":true}\n",
            index, charged ? "true" : "false", powered_batches, mob_fbits(powered_shift));
    return 0;
}

static int powered_failure(mob_fixture *f) {
    CHECK(mob_select(f, 11) == 0 && mob_frame(f, 11) == 0);
    mc_entity_watch_record *record = powered_record(f->actor);
    CHECK(record);
    record->byte_value = 1;
    const mc_client_manager_draw_services services = {f->math, f->runtime.graphics, f->display,
                                                      f->runtime.services.application_classes};
    const unsigned int controls = _mm_getcsr();
    powered_native_blend = f->display->gl.BlendFunc;
    powered_poison = true;
    f->display->gl.BlendFunc = powered_blend;
    const mc_client_manager_status result = mc_client_render_manager_draw_begin(
        f->manager, f->actor, .375f, &services, NULL, &f->call, f->draw_error);
    _mm_setcsr(controls);
    f->display->gl.BlendFunc = powered_native_blend;
    CHECK(!powered_poison && result != MC_CLIENT_MANAGER_OK && f->call &&
          f->draw_error->native_policy && f->draw_error->living &&
          !f->draw_error->living->source_exception);
    const mc_client_living_draw_state *s = &f->draw_error->living->state;
    CHECK(s->pass_attempted[1] && s->pass_result[1] && !s->pass_render_returned[1] &&
          !s->pass_attempted[2] && !s->returned &&
          f->renderer->secondary == f->renderer->own_model);
    CHECK(f->display->source.matrix_mode == GL_MODELVIEW &&
          f->display->source.texture_matrix_active && f->display->source.depth == 1 &&
          !f->display->source.lighting_enabled && f->display->source.requested_blend_enabled &&
          f->display->source.requested_blend_source == GL_ONE &&
          f->display->source.requested_blend_destination == GL_ONE);
    const mc_client_modelview prefix = f->display->source.texture_matrix;
    CHECK(mc_client_render_manager_draw_retire(&f->call, f->draw_error) == MC_CLIENT_MANAGER_OK &&
          f->call == NULL && f->display->source.depth == 1 &&
          memcmp(&prefix, &f->display->source.texture_matrix, sizeof(prefix)) == 0);
    fputs("{\"failure_prefix_retained\":true}\n", f->output);
    return 0;
}

int main(int argc, char **argv) {
    CHECK(argc == 5);
    SDL_SetMainReady();
    mob_fixture *f = calloc(1, sizeof(*f));
    uint8_t *pixels[4] = {0};
    CHECK(f);
    char path[4096];
    CHECK(snprintf(path, sizeof(path), "%s/powered.ndjson", argv[4]) > 0);
    f->output = fopen(path, "wb");
    CHECK(f->output && mob_open(f, argv[1], argv[2], argv[3]) == 0 && mob_prepare(f) == 0);
    powered_uniform = (powered_uniform_fn)SDL_GL_GetProcAddress("glGetUniformfv");
    CHECK(powered_uniform);
    for (unsigned int index = 0; index < 4; ++index) {
        pixels[index] = malloc(256u * 256u * 4u);
        CHECK(pixels[index] && powered_case(f, index, pixels[index]) == 0);
    }
    size_t shell = 0, scrolling = 0;
    for (size_t byte = 0; byte < 256u * 256u * 4u; byte += 4) {
        shell += memcmp(pixels[0] + byte, pixels[1] + byte, 3) != 0;
        scrolling += memcmp(pixels[1] + byte, pixels[2] + byte, 3) != 0;
    }
    CHECK(shell > 16 && scrolling > 16 && memcmp(pixels[0], pixels[3], 256u * 256u * 4u) == 0);
    fprintf(f->output, "{\"visible_shell_pixels\":%zu,\"scrolling_pixels\":%zu}\n", shell,
            scrolling);
    for (size_t index = 0; index < 4; ++index)
        free(pixels[index]);
    CHECK(powered_failure(f) == 0);
    CHECK(!ferror(f->output) && fclose(f->output) == 0 && mob_close(f) == 0);
    free(f);
    printf("Charged Creeper: %u checks;4 genuine profiles\n", checks);
    return 0;
}
