static bool terrain_device_call(mc_client_display *display, bool grouped, const int32_t *ids,
                                size_t count, mc_client_display_error *error) {
    if (!grouped)
        return mc_client_display_lists_call(display, ids, count, error);
    if (source_attribute_profile_for(display) != SOURCE_ATTRIBUTE_PROFILE_MESA_LLVMPIPE)
        return mc_client_display_terrain_lists_call(display, ids, count, error);
    /* Exercise the shared grouping implementation on the software device too. */
    if (!source_enter(display, "source glCallLists", error))
        return false;
    const bool ok = source_lists_execute(display, ids, count, "source glCallLists",
                                         SOURCE_REPLAY_TERRAIN, error);
    return source_leave(display, ok, error);
}

enum { TERRAIN_DEVICE_LISTS = 12, TERRAIN_DEVICE_VERTICES = 6 };

typedef struct terrain_device_state {
    mc_client_modelview modelview, texture_matrix;
    mc_client_modelview stack[SOURCE_MATRIX_DEPTH];
    mc_client_modelview projection_stack[SOURCE_MATRIX_DEPTH];
    mc_client_modelview texture_stack[SOURCE_MATRIX_DEPTH];
    float projection[16], color[4];
    mc_client_source_fog_state fog;
    mc_client_source_attribute_staging staging;
    size_t depth, projection_depth, texture_depth;
    int32_t matrix_mode;
    bool color_known, matrix_changed[3], texture_dirty, texture_active;
    GLint program, vao, buffer;
} terrain_device_state;

static void terrain_device_read(mc_client_display *display, terrain_device_state *out) {
    const mc_client_source_state *s = &display->source;
    *out = (terrain_device_state){0};
    out->modelview = s->modelview;
    out->texture_matrix = s->texture_matrix;
    memcpy(out->projection, s->projection, sizeof(out->projection));
    memcpy(out->stack, s->stack, sizeof(out->stack));
    memcpy(out->projection_stack, s->projection_stack, sizeof(out->projection_stack));
    memcpy(out->texture_stack, s->texture_stack, sizeof(out->texture_stack));
    memcpy(out->color, s->color, sizeof(out->color));
    memcpy(&out->fog, &s->fog, sizeof(out->fog));
    memcpy(&out->staging, &s->attribute_staging, sizeof(out->staging));
    out->depth = s->depth;
    out->projection_depth = s->projection_depth;
    out->texture_depth = s->texture_depth;
    out->matrix_mode = s->matrix_mode;
    out->color_known = s->color_known;
    memcpy(out->matrix_changed, s->matrix_changed_since_push, sizeof(out->matrix_changed));
    out->texture_dirty = s->texture_matrix_dirty;
    out->texture_active = s->texture_matrix_active;
    display->gl.GetIntegerv(GL_CURRENT_PROGRAM, &out->program);
    display->gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &out->vao);
    display->gl.GetIntegerv(GL_ARRAY_BUFFER_BINDING, &out->buffer);
}

static bool terrain_device_same_state(const terrain_device_state *a,
                                      const terrain_device_state *b) {
    return memcmp(&a->modelview, &b->modelview, sizeof(a->modelview)) == 0 &&
           memcmp(&a->texture_matrix, &b->texture_matrix, sizeof(a->texture_matrix)) == 0 &&
           memcmp(a->projection, b->projection, sizeof(a->projection)) == 0 &&
           memcmp(a->stack, b->stack, sizeof(a->stack)) == 0 &&
           memcmp(a->projection_stack, b->projection_stack, sizeof(a->projection_stack)) == 0 &&
           memcmp(a->texture_stack, b->texture_stack, sizeof(a->texture_stack)) == 0 &&
           memcmp(a->color, b->color, sizeof(a->color)) == 0 &&
           memcmp(&a->fog, &b->fog, sizeof(a->fog)) == 0 &&
           memcmp(&a->staging, &b->staging, sizeof(a->staging)) == 0 && a->depth == b->depth &&
           a->projection_depth == b->projection_depth && a->texture_depth == b->texture_depth &&
           a->matrix_mode == b->matrix_mode && a->color_known == b->color_known &&
           memcmp(a->matrix_changed, b->matrix_changed, sizeof(a->matrix_changed)) == 0 &&
           a->texture_dirty == b->texture_dirty && a->texture_active == b->texture_active &&
           a->program == b->program && a->vao == b->vao && a->buffer == b->buffer;
}

static bool terrain_device_same_pixels(const mc_client_capture *a, const mc_client_capture *b) {
    return a->pixels != NULL && b->pixels != NULL && a->width == b->width &&
           a->height == b->height && a->stride == b->stride &&
           memcmp(a->pixels, b->pixels, a->stride * (size_t)a->height) == 0;
}

static uint64_t terrain_device_batches(const mc_client_display *display) {
    return display->terrain_lists == NULL ? 0 : display->terrain_lists->batches;
}

static void terrain_device_vertices(uint8_t bytes[TERRAIN_DEVICE_VERTICES * 32], unsigned int list,
                                    bool replacement) {
    static const float corners[TERRAIN_DEVICE_VERTICES][2] = {{0, 0}, {12, 0},  {12, 15},
                                                              {0, 0}, {12, 15}, {0, 15}};
    memset(bytes, 0, TERRAIN_DEVICE_VERTICES * 32);
    for (size_t i = 0; i < TERRAIN_DEVICE_VERTICES; ++i) {
        const float position[3] = {corners[i][0], corners[i][1], 0};
        const float uv[2] = {corners[i][0] / 12.0f, corners[i][1] / 15.0f};
        uint8_t *vertex = bytes + i * 32;
        memcpy(vertex, position, sizeof(position));
        memcpy(vertex + 12, uv, sizeof(uv));
        vertex[20 + (replacement ? (list + 1u) % 3u : list % 3u)] = 255;
        vertex[23] = 255;
    }
}

static bool terrain_device_define(mc_client_display *display,
                                  mc_client_display_context_lease *lease, int32_t id,
                                  unsigned int list, uint8_t *bytes,
                                  mc_client_display_error *error) {
    if (!triangle_arrays(display, lease, bytes, error) ||
        !mc_client_display_source_pointer(lease, MC_CLIENT_SOURCE_UV_ARRAY, bytes, 12, error) ||
        !mc_client_display_source_array(display, MC_CLIENT_SOURCE_UV_ARRAY, true, error) ||
        !mc_client_display_source_array(display, MC_CLIENT_SOURCE_NORMAL_ARRAY, false, error) ||
        !mc_client_display_lists_begin(display, id, error) ||
        !mc_client_display_source_push(display, error) ||
        !mc_client_display_source_translate(display, 4.0f + (float)(list % 4u) * 10.0f,
                                            4.0f + (float)(list / 4u) * 12.0f, 0.0f, error) ||
        !mc_client_display_source_translate(display, -8.0f, -8.0f, -8.0f, error) ||
        !mc_client_display_source_scale(display, (double)1.000001f, (double)1.000001f,
                                        (double)1.000001f, error) ||
        !mc_client_display_source_translate(display, 8.0f, 8.0f, 8.0f, error) ||
        !mc_client_display_source_batch(lease, bytes, bytes, TERRAIN_DEVICE_VERTICES * 32,
                                        TERRAIN_DEVICE_VERTICES, GL_TRIANGLES, error) ||
        !mc_client_display_source_pop(display, error) ||
        !mc_client_display_lists_end(display, error))
        return false;
    mc_client_source_list_state state;
    return mc_client_display_list_inspect(display, id, &state) && state.defined &&
           !state.building && state.commands == 7 && state.draws == 1 &&
           state.vertices == TERRAIN_DEVICE_VERTICES;
}

static bool terrain_list_device_controls(mc_client_display *display,
                                         mc_client_display_context_lease *lease,
                                         uint8_t resume_bytes[96], mc_client_display_error *error) {
    mc_client_display_list_range *range = NULL;
    mc_client_capture ordinary = {0}, grouped = {0}, original = {0};
    terrain_device_state expected, observed;
    const mc_client_source_state initial = display->source;
    const mc_client_gl native = display->gl;
    bool grouped_path = false;
    const unsigned int initial_csr = _mm_getcsr();
    GLint initial_texture = 0, initial_blend_src = GL_ONE, initial_blend_dst = GL_ZERO;
    native.GetIntegerv(GL_TEXTURE_BINDING_2D, &initial_texture);
    native.GetIntegerv(GL_BLEND_SRC_RGB, &initial_blend_src);
    native.GetIntegerv(GL_BLEND_DST_RGB, &initial_blend_dst);
    const source_is_enabled_fn is_enabled =
        (source_is_enabled_fn)SDL_GL_GetProcAddress("glIsEnabled");
    GLboolean initial_blend = GL_FALSE, initial_depth_test = GL_FALSE, initial_cull = GL_FALSE;
    uint8_t bytes[TERRAIN_DEVICE_LISTS][TERRAIN_DEVICE_VERTICES * 32];
    int32_t ids[TERRAIN_DEVICE_LISTS];
    int32_t base = 0;
    bool result = false;
    bool debug_enabled = false;

    CHECK(is_enabled != NULL);
    initial_blend = is_enabled(GL_BLEND);
    initial_depth_test = is_enabled(GL_DEPTH_TEST);
    initial_cull = is_enabled(GL_CULL_FACE);
    CHECK(display->source.depth == 0 && display->source.projection_depth == 0 &&
          display->source.texture_depth == 0 && source_native_dispatch(display) &&
          source_native_debug_quiet(display) && display->active_query == NULL);
    CHECK(mc_client_display_source_matrix_mode(display, GL_MODELVIEW, error));
    CHECK(mc_client_display_source_load_identity(display, error));
    CHECK(mc_client_display_source_translate(display, 0.0f, 0.0f, -200.0f, error));
    CHECK(mc_client_display_source_lighting_enable(display, false, error));
    CHECK(mc_client_display_source_texture_enable(display, false, error));
    CHECK(mc_client_display_source_fog_enable(display, false, error));
    CHECK(mc_client_display_source_alpha_test(display, false, error));
    CHECK(mc_client_display_source_color_material_enable(display, false, error));
    CHECK(mc_client_display_source_blend_enable(display, false, error));
    CHECK(mc_client_display_source_depth_test(display, false, error));
    CHECK(mc_client_display_source_cull_test(display, false, error));
    CHECK(mc_client_display_source_shade_model(display, GL_SMOOTH, error));
    CHECK(mc_client_display_lists_generate(display, TERRAIN_DEVICE_LISTS + 1, 96, &range, &base,
                                           error));
    for (unsigned int i = 0; i < TERRAIN_DEVICE_LISTS; ++i) {
        ids[i] = base + (int32_t)i;
        terrain_device_vertices(bytes[i], i, false);
        CHECK(terrain_device_define(display, lease, ids[i], i, bytes[i], error));
    }

    grouped_path = false;
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error));
    CHECK(display->source.attribute_staging.flags == 0);
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error));
    terrain_device_read(display, &expected);
    const unsigned int ordinary_csr = _mm_getcsr();
    CHECK(mc_client_display_capture_rgba(display, &ordinary, error) && color_pixels(&ordinary, 0) &&
          color_pixels(&ordinary, 1) && color_pixels(&ordinary, 2));

    if (source_attribute_profile_for(display) == SOURCE_ATTRIBUTE_PROFILE_MESA_LLVMPIPE) {
        CHECK(display->terrain_lists == NULL);
        CHECK(mc_client_display_loading_clear_color_depth(display, error));
        _mm_setcsr(ordinary_csr);
        CHECK(mc_client_display_terrain_lists_call(display, ids, TERRAIN_DEVICE_LISTS, error));
        terrain_device_read(display, &observed);
        CHECK(display->terrain_lists == NULL && terrain_device_same_state(&expected, &observed) &&
              _mm_getcsr() == ordinary_csr);
        CHECK(mc_client_display_capture_rgba(display, &grouped, error) &&
              terrain_device_same_pixels(&ordinary, &grouped));
        mc_client_capture_free(&grouped);
    }

    grouped_path = true;
    const uint64_t first_batches = terrain_device_batches(display);
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    _mm_setcsr(ordinary_csr);
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error));
    CHECK(terrain_device_batches(display) == first_batches && display->terrain_lists != NULL &&
          display->terrain_lists->atlas_uploads == TERRAIN_COPY_LIMIT);
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    _mm_setcsr(ordinary_csr);
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error));
    terrain_device_read(display, &observed);
    CHECK(terrain_device_batches(display) > first_batches &&
          terrain_device_same_state(&expected, &observed) && _mm_getcsr() == ordinary_csr);
    CHECK(mc_client_display_capture_rgba(display, &grouped, error) &&
          terrain_device_same_pixels(&ordinary, &grouped));
    original = ordinary;
    ordinary = (mc_client_capture){0};
    mc_client_capture_free(&grouped);

    /* The middle definition changes while the shared copy still exists. Its
     * first new call may use ordinary fallback, and its next warm call groups. */
    terrain_device_vertices(bytes[2], 2, true);
    CHECK(terrain_device_define(display, lease, ids[2], 2, bytes[2], error));
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error));
    CHECK(mc_client_display_capture_rgba(display, &grouped, error));
    CHECK(!terrain_device_same_pixels(&original, &grouped));
    grouped_path = false;
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error));
    terrain_device_read(display, &expected);
    CHECK(mc_client_display_capture_rgba(display, &ordinary, error) &&
          terrain_device_same_pixels(&ordinary, &grouped));
    mc_client_capture_free(&grouped);
    grouped_path = true;
    const uint64_t replaced_batches = terrain_device_batches(display);
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error));
    terrain_device_read(display, &observed);
    CHECK(terrain_device_batches(display) > replaced_batches &&
          terrain_device_same_state(&expected, &observed));
    CHECK(mc_client_display_capture_rgba(display, &grouped, error) &&
          terrain_device_same_pixels(&ordinary, &grouped));
    mc_client_capture_free(&original);
    original = ordinary;
    ordinary = (mc_client_capture){0};
    mc_client_capture_free(&grouped);

    static const uint8_t texels[16] = {230, 210, 185, 255, 110, 245, 190, 17,
                                       170, 195, 242, 225, 245, 160, 170, 230};
    const mc_image_view image = {2, 2, 8, texels};
    mc_client_texture texture;
    CHECK(mc_client_display_upload_texture(display, &image, false, &texture, error));
    CHECK(mc_client_display_source_texture_enable(display, true, error) &&
          mc_client_display_source_alpha_function(display, GL_GREATER, 0.3f, error) &&
          mc_client_display_source_alpha_test(display, true, error) &&
          mc_client_display_source_blend_function(display, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
                                                  error) &&
          mc_client_display_source_blend_enable(display, true, error) &&
          mc_client_display_source_fog_i(display, GL_FOG_MODE, GL_EXP, error) &&
          mc_client_display_source_fog_f(display, GL_FOG_DENSITY, 0.003f, error) &&
          mc_client_display_source_fog_enable(display, true, error));
    CHECK(mc_client_display_source_matrix_mode(display, GL_TEXTURE, error) &&
          mc_client_display_source_translate(display, 0.125f, -0.125f, 0.0f, error) &&
          mc_client_display_source_matrix_mode(display, GL_MODELVIEW, error));
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    CHECK(mc_client_display_lists_call(display, ids, TERRAIN_DEVICE_LISTS, error));
    terrain_device_read(display, &expected);
    CHECK(mc_client_display_capture_rgba(display, &ordinary, error) &&
          color_pixels(&ordinary, -1) && !terrain_device_same_pixels(&ordinary, &original));
    const uint64_t textured_batches = terrain_device_batches(display);
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error));
    terrain_device_read(display, &observed);
    CHECK(terrain_device_batches(display) == textured_batches + 1 &&
          terrain_device_same_state(&expected, &observed));
    CHECK(mc_client_display_capture_rgba(display, &grouped, error) &&
          terrain_device_same_pixels(&ordinary, &grouped));
    mc_client_capture_free(&ordinary);
    mc_client_capture_free(&grouped);

    /* A native dispatch hook keeps each ordinary boundary and draw count. */
    replay_native = native;
    replay_display = display;
    replay_change_unit = replay_change_bindings = false;
    replay_reentered = false;
    memset(replay_calls, 0, sizeof(replay_calls));
    display->gl.DrawArrays = replay_draw;
    const uint64_t hooked_batches = terrain_device_batches(display);
    const bool hooked =
        terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error);
    display->gl = native;
    CHECK(hooked && replay_calls[REPLAY_DRAW] == TERRAIN_DEVICE_LISTS &&
          terrain_device_batches(display) == hooked_batches);

    if (display->debug_output == SOURCE_DEBUG_SWITCH) {
        const uint64_t debug_batches = terrain_device_batches(display);
        native.Enable(GL_DEBUG_OUTPUT);
        debug_enabled = true;
        const bool drawn =
            terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error);
        native.Disable(GL_DEBUG_OUTPUT);
        debug_enabled = false;
        CHECK(drawn && terrain_device_batches(display) == debug_batches);
    }

    native.Enable((GLenum)UINT32_MAX);
    const uint64_t sticky_batches = terrain_device_batches(display);
    CHECK(!terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error) &&
          error->gl_error == GL_INVALID_ENUM && terrain_device_batches(display) == sticky_batches);
    CHECK(display->source.depth == 1 && display->source.active_calls == 0);
    CHECK(mc_client_display_source_pop(display, error));

    /* Reentry after the first native draw leaves the second list's push and
     * transform published when its active-texture check fails. */
    replay_change_unit = true;
    replay_reentered = false;
    memset(replay_calls, 0, sizeof(replay_calls));
    display->gl.DrawArrays = replay_draw;
    const uint64_t reentry_batches = terrain_device_batches(display);
    const bool reentered =
        terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS, error);
    display->gl = native;
    native.ActiveTexture(GL_TEXTURE0);
    replay_change_unit = false;
    CHECK(!reentered && replay_reentered && replay_calls[REPLAY_DRAW] == 1 &&
          error->status == MC_CLIENT_DISPLAY_UNSUPPORTED_GL &&
          strcmp(error->operation, "source active texture unit") == 0 &&
          terrain_device_batches(display) == reentry_batches && display->source.depth == 1 &&
          display->source.active_calls == 0);
    CHECK(mc_client_display_source_pop(display, error));

    /* An undefined later name preserves the complete rendered prefix. */
    grouped_path = false;
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    CHECK(terrain_device_call(display, grouped_path, ids, TERRAIN_DEVICE_LISTS - 1, error));
    CHECK(mc_client_display_capture_rgba(display, &ordinary, error));
    int32_t missing[TERRAIN_DEVICE_LISTS + 1];
    memcpy(missing, ids, sizeof(ids));
    missing[TERRAIN_DEVICE_LISTS - 1] = base + TERRAIN_DEVICE_LISTS;
    missing[TERRAIN_DEVICE_LISTS] = ids[TERRAIN_DEVICE_LISTS - 1];
    grouped_path = true;
    CHECK(mc_client_display_loading_clear_color_depth(display, error));
    CHECK(!terrain_device_call(display, grouped_path, missing, sizeof(missing) / sizeof(missing[0]),
                               error) &&
          error->status == MC_CLIENT_DISPLAY_UNSUPPORTED_GL && display->source.depth == 0 &&
          display->source.active_calls == 0);
    CHECK(mc_client_display_capture_rgba(display, &grouped, error) &&
          terrain_device_same_pixels(&ordinary, &grouped));
    result = true;
cleanup:
    display->gl = native;
    if (debug_enabled)
        native.Disable(GL_DEBUG_OUTPUT);
    native.ActiveTexture(GL_TEXTURE0);
    native.BindTexture(GL_TEXTURE_2D, (GLuint)initial_texture);
    native.BlendFunc((GLenum)initial_blend_src, (GLenum)initial_blend_dst);
    if (initial_blend)
        native.Enable(GL_BLEND);
    else
        native.Disable(GL_BLEND);
    if (initial_depth_test)
        native.Enable(GL_DEPTH_TEST);
    else
        native.Disable(GL_DEPTH_TEST);
    if (initial_cull)
        native.Enable(GL_CULL_FACE);
    else
        native.Disable(GL_CULL_FACE);
    replay_change_unit = replay_change_bindings = false;
    replay_display = NULL;
    mc_client_capture_free(&ordinary);
    mc_client_capture_free(&grouped);
    mc_client_capture_free(&original);
    if (!mc_client_display_lists_retire(&range, error))
        result = false;

    /* Restore only the caller's live state. GPU cache ownership, list names,
     * buffer capacities and newly initialized programs remain with Display. */
    mc_client_source_state *s = &display->source;
    s->modelview = initial.modelview;
    s->texture_matrix = initial.texture_matrix;
    memcpy(s->projection, initial.projection, sizeof(s->projection));
    memcpy(s->stack, initial.stack, sizeof(s->stack));
    memcpy(s->projection_stack, initial.projection_stack, sizeof(s->projection_stack));
    memcpy(s->texture_stack, initial.texture_stack, sizeof(s->texture_stack));
    s->depth = initial.depth;
    s->projection_depth = initial.projection_depth;
    s->texture_depth = initial.texture_depth;
    s->matrix_mode = initial.matrix_mode;
    memcpy(s->matrix_changed_since_push, initial.matrix_changed_since_push,
           sizeof(s->matrix_changed_since_push));
    memcpy(s->color, initial.color, sizeof(s->color));
    s->color_known = initial.color_known;
    s->fog = initial.fog;
    s->attribute_staging = initial.attribute_staging;
    s->texture_matrix_dirty = true;
    s->texture_matrix_active = initial.texture_matrix_active;
    s->lighting_enabled = initial.lighting_enabled;
    s->texture_enabled = initial.texture_enabled;
    s->fog_enabled = initial.fog_enabled;
    s->alpha_test = initial.alpha_test;
    s->alpha_function_set = initial.alpha_function_set;
    s->alpha_reference = initial.alpha_reference;
    s->shade_flat = initial.shade_flat;
    s->blend_known = initial.blend_known;
    s->requested_blend_enabled = initial.requested_blend_enabled;
    s->blend_function_known = initial.blend_function_known;
    s->requested_blend_source = initial.requested_blend_source;
    s->requested_blend_destination = initial.requested_blend_destination;
    if (!mc_client_display_source_array(display, MC_CLIENT_SOURCE_UV_ARRAY, false, error) ||
        !triangle_arrays(display, lease, resume_bytes, error))
        result = false;
    _mm_setcsr(initial_csr);
    return result;
}
