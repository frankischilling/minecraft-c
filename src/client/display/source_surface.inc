/* Compiled in the real Display translation unit. It uses the single actual
 * owner and GL table; no second Display layout or provider is admitted. */
#include <emmintrin.h>
#include <xmmintrin.h>

/* Native arithmetic admission is reached after effectful context/GL calls.
 * Bits0..5 are sticky exception flags, not unsupported control state. Never
 * repair a driver/callback's controls or roll back its completed GL effects. */
static bool source_fp_admit(const char *operation, mc_client_display_error *error) {
    if ((_mm_getcsr() & 0xffc0u) == 0x1f80u)
        return true;
    return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_FP, operation,
                "strict native FP control state required; prior GL effects retained", 0);
}

/* These profiles describe observed attribute conversion/commit effects, selected
 * only from the actual core context's cached identity. They do not select
 * shaders, lighting equations or reference framebuffer outputs. */
static mc_client_source_attribute_profile source_attribute_profile_for(mc_client_display *display) {
    mc_client_source_state *s = &display->source;
    if (s->attribute_profile_generation != display->native_context_generation) {
        s->attribute_profile = SOURCE_ATTRIBUTE_PROFILE_UNKNOWN;
        if (strcmp(display->info.vendor, "NVIDIA Corporation") == 0 &&
            strcmp(display->info.renderer, "NVIDIA GeForce RTX 3060/PCIe/SSE2") == 0 &&
            strcmp(display->info.version, "3.3.0 NVIDIA 581.42") == 0)
            s->attribute_profile = SOURCE_ATTRIBUTE_PROFILE_NVIDIA_581_42;
        else if (strcmp(display->info.vendor, "Mesa") == 0) {
            const bool mesa25 =
                strcmp(display->info.renderer, "llvmpipe (LLVM 20.1.2, 256 bits)") == 0 &&
                (strcmp(display->info.version, "4.5 (Core Profile) Mesa 25.2.8-0ubuntu0.24.04.4") ==
                     0 ||
                 strcmp(display->info.version, "4.5 (Core Profile) Mesa 25.2.8-0ubuntu0.24.04.5") ==
                     0);
            const bool mesa26_0 =
                strcmp(display->info.renderer, "llvmpipe (LLVM 21.1.8, 256 bits)") == 0 &&
                strcmp(display->info.version, "4.5 (Core Profile) Mesa 26.0.8-1ubuntu0.3") == 0;
            const bool mesa26_2 =
                strcmp(display->info.renderer, "llvmpipe (LLVM 22.1.2, 256 bits)") == 0 &&
                strcmp(display->info.version, "4.6 (Core Profile) Mesa 26.2.4-1ubuntu1~26.04.1") ==
                    0;
            if (mesa25 || mesa26_0 || mesa26_2)
                s->attribute_profile = SOURCE_ATTRIBUTE_PROFILE_MESA_LLVMPIPE;
        }
        s->attribute_profile_generation = display->native_context_generation;
    }
    return s->attribute_profile;
}

#include "source_material_staging.h"

/* Reached only after the batch admits a known profile and strict native FP.
 * Each direct/list formula was observed for all 256 GL_BYTE input values. */
static void source_attribute_normals(mc_client_source_attribute_profile profile, bool compiled,
                                     const uint8_t raw[3], float normal[3]) {
    /* Read only the three normal bytes. The fourth SIMD lane stays zero so
     * unrelated vertex padding cannot add floating-point exception flags. */
    const uint32_t packed = (uint32_t)raw[0] | ((uint32_t)raw[1] << 8u) | ((uint32_t)raw[2] << 16u);
    const __m128i bytes = _mm_cvtsi32_si128((int32_t)packed);
    const __m128i pairs = _mm_unpacklo_epi8(bytes, bytes);
    const __m128i replicated = _mm_unpacklo_epi16(pairs, _mm_srai_epi16(pairs, 15));
    __m128 converted;
    if (compiled) {
        const __m128i signed_bytes = _mm_srai_epi32(replicated, 8);
        const __m128i odd =
            _mm_or_si128(_mm_slli_epi32(signed_bytes, 1), _mm_set_epi32(0, 1, 1, 1));
        converted = _mm_mul_ps(_mm_cvtepi32_ps(odd), _mm_set1_ps(1.0f / 255.0f));
    } else if (profile == SOURCE_ATTRIBUTE_PROFILE_MESA_LLVMPIPE) {
        const __m128i signed_bytes = _mm_srai_epi32(replicated, 8);
        converted = _mm_mul_ps(_mm_cvtepi32_ps(signed_bytes), _mm_set1_ps(1.0f / 127.0f));
        converted = _mm_max_ps(converted, _mm_set1_ps(-1.0f));
    } else {
        /* Preserve the direct signed replicated-16-bit NVIDIA conversion. */
        converted = _mm_div_ps(_mm_cvtepi32_ps(replicated), _mm_set1_ps(32767.0f));
    }
    float values[4];
    _mm_storeu_ps(values, converted);
    memcpy(normal, values, 3u * sizeof(*normal));
}

static void source_attribute_colors(const uint8_t rgba[4], bool multiply, float color[4]) {
    /* All 256 unsigned-byte colors were captured as gl_Color for direct
     * arrays and two compiled-list replays. The profiles reverse which path
     * uses reciprocal multiplication; keep that rounding in every lane. */
    int32_t packed;
    memcpy(&packed, rgba, sizeof(packed));
    const __m128i zero = _mm_setzero_si128();
    const __m128i words = _mm_unpacklo_epi8(_mm_cvtsi32_si128(packed), zero);
    const __m128 bytes = _mm_cvtepi32_ps(_mm_unpacklo_epi16(words, zero));
    _mm_storeu_ps(color, multiply ? _mm_mul_ps(bytes, _mm_set1_ps(1.0f / 255.0f))
                                  : _mm_div_ps(bytes, _mm_set1_ps(255.0f)));
}

static inline void source_decode_vertex_prefix(const uint8_t *raw, bool has_uv,
                                               const float *current_color, bool multiply_color,
                                               float position[3], float uv[2], float color[4]) {
    memcpy(position, raw, 3u * sizeof(float));
    if (has_uv)
        memcpy(uv, raw + 12, 2u * sizeof(float));
    else
        uv[0] = uv[1] = 0;
    if (current_color == NULL)
        source_attribute_colors(raw + 20, multiply_color, color);
    else
        memcpy(color, current_color, 4u * sizeof(float));
}

static void source_attribute_batch_complete(mc_client_source_state *s,
                                            mc_client_source_attribute_profile profile,
                                            unsigned arrays, bool compiled, int32_t count,
                                            const mc_client_source_gpu_vertex *last) {
    const unsigned color_bit = 1u << MC_CLIENT_SOURCE_COLOR_ARRAY;
    const unsigned normal_bit = 1u << MC_CLIENT_SOURCE_NORMAL_ARRAY;
    /* Mesa list array draws retain the prior current attributes, including
     * any explicit Color command replayed before this draw. NVIDIA adopts
     * the final array attributes. Direct color arrays remain unspecified. */
    const bool adopt = compiled && count > 0 && profile == SOURCE_ATTRIBUTE_PROFILE_NVIDIA_581_42;
    /* Original NW six-face normal-array draws followed by a no-normal draw
     * retain the actual prior normal on these two measured profiles. Both
     * queried/unqueried fixed-pipeline pixels and gl_Normal feedback agree;
     * this does not assign the last array normal or repair unknown input. */
    const bool retain_direct_normal = profile == SOURCE_ATTRIBUTE_PROFILE_NVIDIA_581_42 ||
                                      profile == SOURCE_ATTRIBUTE_PROFILE_MESA_LLVMPIPE;
    if ((arrays & color_bit) != 0) {
        if (adopt) {
            memcpy(s->color, last->color, sizeof(s->color));
            s->color_known = true;
            source_material_color(&s->fog, s->color, true);
        } else if (!compiled) {
            s->color_known = false;
            source_material_color_unknown(&s->fog);
            s->attribute_staging.color_known = false;
        }
    }
    if ((arrays & normal_bit) != 0) {
        if (adopt) {
            memcpy(s->fog.normal, last->normal, sizeof(s->fog.normal));
            s->fog.normal_known = true;
        } else if (!compiled && !retain_direct_normal) {
            s->fog.normal_known = false;
            s->attribute_staging.normal_known = false;
        }
    }
}

static void source_initialize(mc_client_display *display) {
    mc_client_source_state *s = &display->source;
    if (s->initialized)
        return;
    s->color[0] = s->color[1] = s->color[2] = s->color[3] = 1.0f;
    s->color_known = true;
    s->line_width = 1.0f;
    s->fog.mode = GL_EXP;
    s->fog.distance_mode = 34140; /* GL_EYE_PLANE_ABSOLUTE_NV. */
    s->fog.density = 1.0f;
    s->fog.end = 1.0f;
    s->fog.normal[2] = 1.0f;
    s->fog.material_face = GL_FRONT_AND_BACK;
    s->fog.material_mode = GL_AMBIENT_AND_DIFFUSE;
    const mc_client_modelview identity = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
    s->modelview = identity;
    s->texture_matrix = identity;
    s->texture_matrix_dirty = true;
    memcpy(s->projection, identity.column_major, sizeof(s->projection));
    s->matrix_mode = GL_MODELVIEW;
    s->matrix_changed_since_push[0] = s->matrix_changed_since_push[1] =
        s->matrix_changed_since_push[2] = true;
    s->next_list_base = 1;
    source_lighting_initialize(s);
    source_material_initialize(&s->fog);
    s->initialized = true;
}

static bool source_enter(mc_client_display *display, const char *operation,
                         mc_client_display_error *error) {
    if (display == NULL || display->source.active_calls != 0)
        return fail(error,
                    display == NULL ? MC_CLIENT_DISPLAY_INVALID_ARGUMENT : MC_CLIENT_DISPLAY_BUSY,
                    operation, "source context operation active/null", 0);
    if (!current(display, operation, error))
        return false;
    source_initialize(display);
    (void)source_attribute_profile_for(display);
    ++display->source.active_calls;
    return true;
}

static bool source_leave(mc_client_display *display, bool ok, mc_client_display_error *error) {
    --display->source.active_calls;
    return ok ? success(error) : false;
}

static bool source_setting_enter(mc_client_display *display, const char *operation,
                                 mc_client_display_error *error) {
    if (!source_enter(display, operation, error))
        return false;
    if (display->source.compiling != NULL)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, operation,
                                 "compiled selected-state path", 0),
                            error);
    return true;
}

static void source_matrix_copy(const mc_client_source_state *state, mc_client_modelview *matrix) {
    if (state->matrix_mode == GL_PROJECTION)
        memcpy(matrix->column_major, state->projection, sizeof(state->projection));
    else if (state->matrix_mode == GL_TEXTURE)
        *matrix = state->texture_matrix;
    else
        *matrix = state->modelview;
}

static size_t source_matrix_index(const mc_client_source_state *state) {
    return state->matrix_mode == GL_TEXTURE ? 2u : state->matrix_mode == GL_PROJECTION ? 1u : 0u;
}

static void source_matrix_changed(mc_client_source_state *state) {
    state->matrix_changed_since_push[source_matrix_index(state)] = true;
}

static void source_matrix_store(mc_client_source_state *state, const mc_client_modelview *matrix) {
    source_matrix_changed(state);
    if (state->matrix_mode == GL_PROJECTION)
        memcpy(state->projection, matrix->column_major, sizeof(state->projection));
    else if (state->matrix_mode == GL_TEXTURE) {
        static const mc_client_modelview identity = {
            {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
        state->texture_matrix = *matrix;
        state->texture_matrix_active = memcmp(matrix, &identity, sizeof(identity)) != 0;
        state->texture_matrix_dirty = true;
    } else
        state->modelview = *matrix;
}

static size_t *source_matrix_depth(mc_client_source_state *state) {
    if (state->matrix_mode == GL_TEXTURE)
        return &state->texture_depth;
    return state->matrix_mode == GL_PROJECTION ? &state->projection_depth : &state->depth;
}

static mc_client_modelview *source_matrix_stack(mc_client_source_state *state) {
    if (state->matrix_mode == GL_TEXTURE)
        return state->texture_stack;
    return state->matrix_mode == GL_PROJECTION ? state->projection_stack : state->stack;
}

static __m128i source_matrix_nonfinite(__m128 values) {
    const __m128i exponent = _mm_set1_epi32(0x7f800000);
    return _mm_cmpeq_epi32(_mm_and_si128(_mm_castps_si128(values), exponent), exponent);
}

static bool source_matrix_finite(__m128 a, __m128 b, __m128 c, __m128 d) {
    const __m128i ab = _mm_or_si128(source_matrix_nonfinite(a), source_matrix_nonfinite(b));
    const __m128i cd = _mm_or_si128(source_matrix_nonfinite(c), source_matrix_nonfinite(d));
    return _mm_movemask_ps(_mm_castsi128_ps(_mm_or_si128(ab, cd))) == 0;
}

/* The strict FP admission precedes this operation. Each lane follows one
 * scalar row's rounded products and sums. Nonfinite operands keep the scalar
 * path's NaN payload selection. */
static void source_translate_values(mc_client_modelview *matrix, float x, float y, float z) {
    float *columns = matrix->column_major;
    const __m128 a = _mm_loadu_ps(columns), b = _mm_loadu_ps(columns + 4);
    const __m128 c = _mm_loadu_ps(columns + 8), d = _mm_loadu_ps(columns + 12);
    const __m128 offsets = _mm_setr_ps(x, y, z, 0.0f);
    if (source_matrix_finite(a, b, c, d) &&
        _mm_movemask_ps(_mm_castsi128_ps(source_matrix_nonfinite(offsets))) == 0) {
        const __m128 px = _mm_mul_ps(a, _mm_set1_ps(x));
        const __m128 py = _mm_mul_ps(b, _mm_set1_ps(y));
        const __m128 pz = _mm_mul_ps(c, _mm_set1_ps(z));
        const __m128 xy = _mm_add_ps(px, py);
        const __m128 xyz = _mm_add_ps(xy, pz);
        _mm_storeu_ps(columns + 12, _mm_add_ps(xyz, d));
    } else {
        mc_client_source_translate_scalar(matrix, x, y, z, true);
    }
}

static void source_matrix_translate(mc_client_source_state *state, float x, float y, float z) {
    source_material_vertices(state);
    mc_client_modelview matrix;
    source_matrix_copy(state, &matrix);
    source_translate_values(&matrix, x, y, z);
    source_matrix_store(state, &matrix);
}

/* Immediate execution and list replay share the actual selected matrix and
 * stacks. GL_COMPILE records these operations without reading either stack. */
static bool source_matrix_push(mc_client_source_state *state, mc_client_display_error *error) {
    size_t *depth = source_matrix_depth(state);
    mc_client_modelview *stack = source_matrix_stack(state);
    if (*depth >= SOURCE_MATRIX_DEPTH)
        return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source matrix push", "stack limit",
                    0);
    source_matrix_copy(state, &stack[(*depth)++]);
    state->matrix_changed_since_push[source_matrix_index(state)] = false;
    return true;
}

static bool source_matrix_pop(mc_client_source_state *state, mc_client_display_error *error) {
    size_t *depth = source_matrix_depth(state);
    mc_client_modelview *stack = source_matrix_stack(state);
    if (*depth == 0)
        return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source matrix pop", "stack underflow",
                    0);
    mc_client_modelview current_matrix;
    source_matrix_copy(state, &current_matrix);
    if (state->matrix_changed_since_push[source_matrix_index(state)]) {
        /* Different numerical bytes prove Mesa's complete GLmatrix differs.
         * Equal elements do not prove equal inverse/type/dirty metadata. The
         * latter boundary is observable only with stored attributes pending. */
        if (memcmp(&current_matrix, &stack[*depth - 1], sizeof(current_matrix)) != 0)
            source_material_vertices(state);
        else if (source_material_is_staged(state) &&
                 (state->attribute_staging.flags & SOURCE_STAGE_STORED) != 0)
            return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source matrix pop",
                        "equal numerical matrices require unimplemented Mesa inverse/type metadata",
                        0);
    }
    source_matrix_store(state, &stack[--(*depth)]);
    return true;
}

static void source_scale_values(mc_client_modelview *matrix, double x, double y, double z) {
    const float scale[3] = {_mm_cvtss_f32(_mm_cvtsd_ss(_mm_setzero_ps(), _mm_set_sd(x))),
                            _mm_cvtss_f32(_mm_cvtsd_ss(_mm_setzero_ps(), _mm_set_sd(y))),
                            _mm_cvtss_f32(_mm_cvtsd_ss(_mm_setzero_ps(), _mm_set_sd(z)))};
    float *columns = matrix->column_major;
    const __m128 a = _mm_loadu_ps(columns), b = _mm_loadu_ps(columns + 4);
    const __m128 c = _mm_loadu_ps(columns + 8);
    if (source_matrix_finite(a, b, c, _mm_setr_ps(scale[0], scale[1], scale[2], 0.0f))) {
        _mm_storeu_ps(columns, _mm_mul_ps(a, _mm_set1_ps(scale[0])));
        _mm_storeu_ps(columns + 4, _mm_mul_ps(b, _mm_set1_ps(scale[1])));
        _mm_storeu_ps(columns + 8, _mm_mul_ps(c, _mm_set1_ps(scale[2])));
    } else {
        for (size_t col = 0; col < 3; ++col)
            for (size_t row = 0; row < 4; ++row)
                columns[col * 4 + row] =
                    mc_client_source_matrix_product(columns[col * 4 + row], scale[col], true);
    }
}

static void source_matrix_scale(mc_client_source_state *state, double x, double y, double z) {
    source_material_vertices(state);
    mc_client_modelview matrix;
    source_matrix_copy(state, &matrix);
    source_scale_values(&matrix, x, y, z);
    source_matrix_store(state, &matrix);
}

bool mc_client_display_source_get_error(mc_client_display *display, uint32_t *value,
                                        mc_client_display_error *error) {
    if (value == NULL)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "source glGetError output",
                    "null output", 0);
    if (!source_enter(display, "source glGetError", error))
        return false;
    if (display->gl.GetError == NULL)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glGetError",
                                 "actual function address unavailable", 0),
                            error);
    const uint32_t result = (uint32_t)display->gl.GetError();
    *value = result;
    return source_leave(display, true, error);
}

bool mc_client_display_context_acquire(mc_client_display *display,
                                       mc_client_display_context_lease **out,
                                       mc_client_display_error *error) {
    if (out == NULL || display == NULL)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "graphics context lease",
                    "null argument", 0);
    if (display->source.active_calls != 0)
        return fail(error, MC_CLIENT_DISPLAY_BUSY, "graphics context lease",
                    "source operation active", 0);
    if (!current(display, "graphics context lease", error))
        return false;
    if (display->source.context_holds == SIZE_MAX ||
        display->source.next_context_generation == UINT64_MAX)
        return fail(error, MC_CLIENT_DISPLAY_LIMIT, "graphics context lease", "hold limit", 0);
    mc_client_display_context_lease *lease = calloc(1, sizeof(*lease));
    if (lease == NULL)
        return fail(error, MC_CLIENT_DISPLAY_ALLOCATION_FAILED, "graphics context lease",
                    "allocation failed", 0);
    lease->display = display;
    lease->generation = ++display->source.next_context_generation;
    ++display->source.context_holds;
    *out = lease;
    return success(error);
}

bool mc_client_display_context_release(mc_client_display_context_lease **slot,
                                       mc_client_display_error *error) {
    if (slot == NULL)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "release graphics context lease",
                    "null slot", 0);
    if (*slot != NULL) {
        for (unsigned i = 0; i < 4; ++i)
            if ((*slot)->display->source.array_contexts[i] == (*slot)->generation)
                (*slot)->display->source.pointers &= ~(1u << i);
        --(*slot)->display->source.context_holds;
        free(*slot);
        *slot = NULL;
    }
    return success(error);
}

bool mc_client_display_source_pointer(mc_client_display_context_lease *lease,
                                      mc_client_source_array array, const void *buffer,
                                      size_t offset, mc_client_display_error *error) {
    if (lease == NULL || buffer == NULL)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "source client pointer",
                    "actual context/buffer required", 0);
    mc_client_display *display = lease->display;
    if ((unsigned)array > (unsigned)MC_CLIENT_SOURCE_NORMAL_ARRAY)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "source client pointer",
                    "invalid selector", 0);
    if (!source_enter(display, "source client pointer", error))
        return false;
    /* Pointer offsets/types are the genuine nw32-byte layout. Host pointers
     * remain borrowed only by the following batch call, never retained. */
    display->source.pointers |= 1u << (unsigned)array;
    display->source.array_buffers[array] = buffer;
    display->source.array_contexts[array] = lease->generation;
    display->source.array_offsets[array] = offset;
    return source_leave(display, true, error);
}

bool mc_client_display_source_array(mc_client_display *display, mc_client_source_array array,
                                    bool enabled, mc_client_display_error *error) {
    if ((unsigned)array > (unsigned)MC_CLIENT_SOURCE_NORMAL_ARRAY)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "source client array",
                    "invalid selector", 0);
    if (!source_enter(display, "source client array", error))
        return false;
    const unsigned mask = 1u << (unsigned)array;
    if (enabled)
        display->source.arrays |= mask;
    else
        display->source.arrays &= ~mask;
    return source_leave(display, true, error);
}

static mc_client_source_command *source_append(mc_client_display *display,
                                               mc_client_source_command_kind kind, size_t bytes,
                                               mc_client_display_error *error) {
    mc_client_source_state *s = &display->source;
    mc_client_display_list_range *range = s->compiling_range;
    if (bytes > SOURCE_COMMAND_BYTES - sizeof(mc_client_source_command) ||
        sizeof(mc_client_source_command) + bytes >
            SOURCE_RETAINED_COMMAND_BYTES - s->command_bytes ||
        range->command_count >= range->max_commands) {
        fail(error, MC_CLIENT_DISPLAY_LIMIT, "source command definition",
             "command byte/count limit", 0);
        return NULL;
    }
    const size_t charge = sizeof(mc_client_source_command) + bytes;
    mc_client_source_command *command = malloc(charge);
    if (command == NULL) {
        fail(error, MC_CLIENT_DISPLAY_ALLOCATION_FAILED, "source command definition",
             "allocation failed", 0);
        return NULL;
    }
    /* The draw caller copies the complete trailing payload before leaving. */
    *command = (mc_client_source_command){.kind = kind, .charge = charge};
    mc_client_source_definition *pending = s->compiling->pending;
    if (pending->last == NULL)
        pending->first = command;
    else
        pending->last->next = command;
    pending->last = command;
    ++pending->commands;
    pending->bytes += command->charge;
    ++range->command_count;
    s->command_bytes += command->charge;
    return command;
}

#include "source_lighting_draw.inc"
#include "source_lighting_numeric.h"
#include "source_lighting_shader.h"

static void source_gpu_vertex_prefix_layout(mc_client_display *display, GLsizei stride) {
    display->gl.EnableVertexAttribArray(0);
    display->gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                                    (const void *)offsetof(mc_client_source_gpu_vertex, position));
    display->gl.EnableVertexAttribArray(1);
    display->gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                                    (const void *)offsetof(mc_client_source_gpu_vertex, uv));
    display->gl.EnableVertexAttribArray(2);
    display->gl.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
                                    (const void *)offsetof(mc_client_source_gpu_vertex, color));
}

static void source_gpu_vertex_layout(mc_client_display *display) {
    const GLsizei stride = (GLsizei)sizeof(mc_client_source_gpu_vertex);
    source_gpu_vertex_prefix_layout(display, stride);
    display->gl.EnableVertexAttribArray(3);
    display->gl.VertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride,
                                    (const void *)offsetof(mc_client_source_gpu_vertex, normal));
}

#include "source_vertex_cache.inc"

static bool source_gpu_construct(mc_client_display *display, mc_client_display_error *error) {
    mc_client_source_state *s = &display->source;
    if (s->program != 0 && s->vao != 0 && s->vbo != 0)
        return true;
    /* A failed lazy GPU constructor retains its real partial names for native
     * Display cleanup. It is not retried over a retained partial program. */
    if (s->vertex_shader != 0 || s->fragment_shader != 0 || s->program != 0 || s->vao != 0 ||
        s->vbo != 0)
        return fail(error, MC_CLIENT_DISPLAY_GL_ERROR, "source GPU constructor",
                    "previous partial GPU constructor", 0);
    if (!shader(display, GL_VERTEX_SHADER, source_vertex_shader, &s->vertex_shader, error) ||
        !shader(display, GL_FRAGMENT_SHADER, source_fragment_shader, &s->fragment_shader, error))
        return false;
    s->program = display->gl.CreateProgram();
    if (!gl_check(display, "create source GPU program", error))
        return false;
    if (s->program == 0)
        return fail(error, MC_CLIENT_DISPLAY_GL_ERROR, "create source GPU program", "zero name", 0);
    display->gl.AttachShader(s->program, s->vertex_shader);
    display->gl.AttachShader(s->program, s->fragment_shader);
    display->gl.LinkProgram(s->program);
    GLint linked = GL_FALSE;
    display->gl.GetProgramiv(s->program, GL_LINK_STATUS, &linked);
    if (!gl_check(display, "link source GPU program", error))
        return false;
    if (linked != GL_TRUE) {
        char log[256] = {0};
        display->gl.GetProgramInfoLog(s->program, (GLsizei)sizeof(log), NULL, log);
        log[sizeof(log) - 1] = '\0';
        if (!gl_check(display, "source GPU link diagnostic", error))
            return false;
        return fail(error, MC_CLIENT_DISPLAY_GL_ERROR, "link source GPU program", log, 0);
    }
    display->gl.UseProgram(s->program);
    s->projection_uniform = display->gl.GetUniformLocation(s->program, "projection");
    s->modelview_uniform = display->gl.GetUniformLocation(s->program, "modelview");
    s->texture_matrix_uniform = display->gl.GetUniformLocation(s->program, "textureMatrix");
    s->texture_matrix_active_uniform =
        display->gl.GetUniformLocation(s->program, "textureMatrixActive");
    s->textured_uniform = display->gl.GetUniformLocation(s->program, "textured");
    s->clamp_s_uniform = display->gl.GetUniformLocation(s->program, "legacyClampS");
    s->clamp_t_uniform = display->gl.GetUniformLocation(s->program, "legacyClampT");
    s->alpha_uniform = display->gl.GetUniformLocation(s->program, "alphaTest");
    s->alpha_reference_uniform = display->gl.GetUniformLocation(s->program, "alphaReference");
    s->fog_enabled_uniform = display->gl.GetUniformLocation(s->program, "fogEnabled");
    s->fog_mode_uniform = display->gl.GetUniformLocation(s->program, "fogMode");
    s->fog_distance_uniform = display->gl.GetUniformLocation(s->program, "fogDistance");
    s->fog_color_uniform = display->gl.GetUniformLocation(s->program, "fogColor");
    s->fog_density_uniform = display->gl.GetUniformLocation(s->program, "fogDensity");
    s->fog_start_uniform = display->gl.GetUniformLocation(s->program, "fogStart");
    s->fog_end_uniform = display->gl.GetUniformLocation(s->program, "fogEnd");
    const GLint image = display->gl.GetUniformLocation(s->program, "image");
    if (!gl_check(display, "source GPU uniforms", error))
        return false;
    if (s->projection_uniform < 0 || s->modelview_uniform < 0 || s->texture_matrix_uniform < 0 ||
        s->texture_matrix_active_uniform < 0 || s->textured_uniform < 0 || s->alpha_uniform < 0 ||
        s->alpha_reference_uniform < 0 || image < 0 || s->clamp_s_uniform < 0 ||
        s->clamp_t_uniform < 0)
        return fail(error, MC_CLIENT_DISPLAY_GL_ERROR, "source GPU uniforms", "missing uniform", 0);
    if (s->fog_enabled_uniform < 0 || s->fog_mode_uniform < 0 || s->fog_distance_uniform < 0 ||
        s->fog_color_uniform < 0 || s->fog_density_uniform < 0 || s->fog_start_uniform < 0 ||
        s->fog_end_uniform < 0)
        return fail(error, MC_CLIENT_DISPLAY_GL_ERROR, "source GPU fog uniforms", "missing uniform",
                    0);
    if (!source_lighting_uniforms(display, error))
        return false;
    display->gl.Uniform1i(image, 0);
    display->gl.GenVertexArrays(1, &s->vao);
    display->gl.GenBuffers(1, &s->vbo);
    if (!gl_check(display, "source GPU vertex storage", error))
        return false;
    if (s->vao == 0 || s->vbo == 0)
        return fail(error, MC_CLIENT_DISPLAY_GL_ERROR, "source GPU vertex storage", "zero name", 0);
    display->gl.BindVertexArray(s->vao);
    display->gl.BindBuffer(GL_ARRAY_BUFFER, s->vbo);
    source_gpu_vertex_layout(display);
    return gl_check(display, "source GPU vertex layout", error);
}

static bool source_gpu_create(mc_client_display *display, mc_client_display_error *error) {
    mc_client_source_state *s = &display->source;
    if (s->gpu_phase == 2)
        return true;
    if (s->gpu_phase == 3) {
        if (error != NULL)
            *error = s->gpu_failure;
        return false;
    }
    s->gpu_phase = 1;
    mc_client_display_error detail = {0};
    const bool ok = source_gpu_construct(display, &detail);
    s->gpu_phase = ok ? 2u : 3u;
    if (!ok)
        s->gpu_failure = detail;
    if (error != NULL)
        *error = detail;
    return ok;
}

typedef struct source_replay_state {
    bool drew, fragment_uniforms, projection_uploaded, modelview_uploaded;
    bool texture_unit_checked, texture_sampled;
    GLuint vao, vbo;
    int clamp_s, clamp_t;
    int sampled_clamp_s, sampled_clamp_t;
} source_replay_state;

static void source_replay_matrix_changed(source_replay_state *replay,
                                         const mc_client_source_state *state) {
    if (state->matrix_mode == GL_PROJECTION)
        replay->projection_uploaded = false;
    else if (state->matrix_mode == GL_MODELVIEW)
        replay->modelview_uploaded = false;
}

static bool source_execute_batch(mc_client_display *display, mc_client_source_draw_command *draw,
                                 source_replay_state *replay, mc_client_display_error *error) {
    const bool compiled = replay != NULL;
    const uint8_t *data = draw->bytes;
    const int32_t count = draw->count, mode = draw->mode;
    const unsigned arrays = draw->arrays;
    mc_client_source_state *s = &display->source;
    const unsigned vertex_bit = 1u << MC_CLIENT_SOURCE_VERTEX_ARRAY;
    const unsigned uv_bit = 1u << MC_CLIENT_SOURCE_UV_ARRAY;
    const unsigned color_bit = 1u << MC_CLIENT_SOURCE_COLOR_ARRAY;
    const unsigned normal_bit = 1u << MC_CLIENT_SOURCE_NORMAL_ARRAY;
    if (s->vbo_capacity_uncertain)
        return fail(error, MC_CLIENT_DISPLAY_GL_ERROR, "source VBO capacity",
                    "prior upload allocation is uncertain", 0);
    /* source_enter initialized the actual projection/modelview defaults.
     * Camera matrix calls replace that same ledger; drawing does not require
     * the unrelated loading-screen projection method to have run first. */
    if (count < 0 ||
        (mode != GL_TRIANGLES && mode != GL_TRIANGLE_FAN && mode != GL_LINES &&
         mode != GL_LINE_STRIP) ||
        (arrays & vertex_bit) == 0 || (size_t)count > draw->size / 32u ||
        (size_t)count > SOURCE_COMMAND_BYTES / sizeof(mc_client_source_gpu_vertex))
        return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source interleaved draw",
                    "unsupported mode/span/client vertex state", 0);
    if (!source_material_profile_admit(display, false, "source material draw", error))
        return false;
    /* Unlit draws with no staged changes only consume current color and normal.
     * Nested source calls are refused, and native texture calls can only flush
     * attributes already staged. Leave live materials in place on this path. */
    const bool full_snapshot =
        s->lighting_enabled || (source_material_is_staged(s) && s->attribute_staging.flags != 0);
    source_draw_state candidate;
    source_material_prepare_draw(s, &candidate, full_snapshot);
    if (!candidate.lighting_enabled && (arrays & color_bit) == 0 && !candidate.color_known)
        return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source current color",
                    "unspecified color after prior color-array draw", 0);
    if (!source_lighting_admit(&candidate, arrays, error))
        return false;
    if (s->texture_enabled && (arrays & uv_bit) == 0)
        return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source current texture coordinate",
                    "nonarray textured-coordinate path", 0);
    const mc_client_source_attribute_profile attribute_profile =
        source_attribute_profile_for(display);
    if (count > 0 && (arrays & (color_bit | normal_bit)) != 0 &&
        attribute_profile == SOURCE_ATTRIBUTE_PROFILE_UNKNOWN)
        return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source attribute profile",
                    "native implementation has no measured source array attribute profile", 0);
    if (!source_fp_admit("source native draw conversion FP", error))
        return false;
    /* Replay itself makes no texture changes. Keep each draw's native error checks,
     * and query again if an intervening Display call reached the context. */
    GLint unit = GL_TEXTURE0;
    if (replay == NULL || !replay->texture_unit_checked || s->native_current_reentered) {
        unit = 0;
        display->gl.GetIntegerv(GL_ACTIVE_TEXTURE, &unit);
    }
    if (!gl_check(display, "source active texture unit", error))
        return false;
    if (unit != GL_TEXTURE0)
        return fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source active texture unit",
                    "nondefault unit path", 0);
    if (replay != NULL)
        replay->texture_unit_checked = true;
    int clamp_s = 0, clamp_t = 0;
    if (s->texture_enabled && count > 0) {
        if (replay != NULL && replay->texture_sampled && !s->native_current_reentered) {
            if (!gl_check(display, "source texture sampling binding", error))
                return false;
            clamp_s = replay->sampled_clamp_s;
            clamp_t = replay->sampled_clamp_t;
        } else {
            if (!source_texture_bound_sampling(display, &clamp_s, &clamp_t, error))
                return false;
            if (replay != NULL) {
                replay->texture_sampled = true;
                replay->sampled_clamp_s = clamp_s;
                replay->sampled_clamp_t = clamp_t;
            }
        }
    }
    if (!source_fp_admit("source native draw conversion FP after texture query", error))
        return false;
    /* The normal transform fills all elements on success. Unlit paths do not read it. */
    float normal_matrix[16];
    float normal_scale = 1;
    if (candidate.lighting_enabled &&
        !source_normal_transform(&candidate, normal_matrix, &normal_scale, error))
        return false;
    const size_t allocation = (size_t)count * sizeof(mc_client_source_gpu_vertex);
    const float *current_color = (arrays & color_bit) == 0 ? candidate.color : NULL;
    const float *current_normal = (arrays & normal_bit) == 0 ? candidate.fog.normal : NULL;
    const size_t cached_bytes = (size_t)count * SOURCE_CACHE_VERTEX_BYTES;
    source_cached_vertices *entry = NULL;
    if (compiled && !candidate.lighting_enabled && count >= SOURCE_CACHE_MIN_VERTICES &&
        cached_bytes <= SOURCE_CACHE_BYTES)
        entry = source_vertex_cache_slot(display, data, cached_bytes, draw->cache_slot_hint);
    const bool hit = entry != NULL &&
                     source_vertex_cache_matches(entry, data, display->native_context_generation,
                                                 attribute_profile, current_color, current_normal);
    /* Unlit replay can use the converted buffer and its final attributes. */
    const size_t conversion_count = hit ? 0 : (size_t)count;
    const bool compact = entry != NULL && current_normal != NULL;
    const size_t conversion_bytes = compact ? cached_bytes : allocation;
    void *storage = conversion_count == 0 ? NULL : malloc(conversion_bytes);
    if (conversion_count != 0 && storage == NULL)
        return fail(error, MC_CLIENT_DISPLAY_ALLOCATION_FAILED, "source draw conversion",
                    "allocation failed", 0);
    const bool multiply_color =
        attribute_profile == SOURCE_ATTRIBUTE_PROFILE_MESA_LLVMPIPE ? !compiled : compiled;
    const bool has_uv = (arrays & uv_bit) != 0;
    mc_client_source_gpu_vertex *vertices = compact ? NULL : storage;
    mc_client_source_gpu_vertex compact_last;
    if (compact && conversion_count != 0) {
        /* An unlit cache entry with a current normal needs that normal only
         * in its final source attributes. Decode the vertex prefix in place. */
        source_cached_vertex_prefix *packed = storage;
        for (size_t i = 0; i < conversion_count; ++i)
            source_decode_vertex_prefix(data + i * 32u, has_uv, current_color, multiply_color,
                                        packed[i].position, packed[i].uv, packed[i].color);
        memcpy(&compact_last, &packed[conversion_count - 1u], SOURCE_CACHE_VERTEX_BYTES);
        memcpy(compact_last.normal, current_normal, sizeof(compact_last.normal));
    } else {
        for (size_t i = 0; i < conversion_count; ++i) {
            const uint8_t *raw = data + i * 32u;
            source_decode_vertex_prefix(raw, has_uv, current_color, multiply_color,
                                        vertices[i].position, vertices[i].uv, vertices[i].color);
            if (current_normal == NULL)
                source_attribute_normals(attribute_profile, compiled, raw + 24, vertices[i].normal);
            else
                memcpy(vertices[i].normal, current_normal, sizeof(vertices[i].normal));
        }
    }
    if (!source_lighting_numeric_admit(&candidate, vertices, (size_t)count, normal_matrix,
                                       normal_scale, error)) {
        free(storage);
        return false;
    }
    if (full_snapshot)
        source_material_publish(s, &candidate);
    bool ok = source_gpu_create(display, error);
    if (ok) {
        /* A renderer that reentered this context could replace native bindings
         * and uniforms. Reestablish our state for each remaining replay draw. */
        if (replay != NULL && s->native_current_reentered)
            *replay = (source_replay_state){0};
        if (replay == NULL || !replay->drew)
            display->gl.UseProgram(s->program);
        if (entry != NULL) {
            source_vertex_cache_touch(display->source_cache, entry);
            if (hit) {
                if (replay->vao != entry->vao)
                    display->gl.BindVertexArray(entry->vao);
                if (replay->vbo != entry->vbo)
                    display->gl.BindBuffer(GL_ARRAY_BUFFER, entry->vbo);
                ok = gl_check(display, "source VBO upload", error);
            } else {
                ok = source_vertex_cache_upload(display, entry, draw, cached_bytes,
                                                attribute_profile, current_color, current_normal,
                                                storage, compact ? &compact_last : NULL, error);
            }
            if (ok) {
                replay->vao = entry->vao;
                replay->vbo = entry->vbo;
            }
        } else {
            if (replay == NULL || replay->vao != s->vao)
                display->gl.BindVertexArray(s->vao);
            if (replay == NULL || replay->vbo != s->vbo)
                display->gl.BindBuffer(GL_ARRAY_BUFFER, s->vbo);
            if (allocation > s->vbo_bytes) {
                display->gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)allocation, vertices,
                                       GL_STREAM_DRAW);
                if (!gl_check(display, "source VBO allocation/upload", error)) {
                    s->vbo_capacity_uncertain = true;
                    ok = false;
                } else
                    s->vbo_bytes = allocation;
            } else if (allocation != 0) {
                display->gl.BufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)allocation, vertices);
                ok = gl_check(display, "source VBO upload", error);
            }
            if (ok && replay != NULL) {
                replay->vao = s->vao;
                replay->vbo = s->vbo;
            }
        }
    }
    if (ok) {
        if (s->texture_matrix_dirty || s->native_current_reentered) {
            display->gl.UniformMatrix4fv(s->texture_matrix_uniform, 1, GL_FALSE,
                                         s->texture_matrix.column_major);
            display->gl.Uniform1i(s->texture_matrix_active_uniform,
                                  s->texture_matrix_active ? 1 : 0);
            s->texture_matrix_dirty = false;
        }
        if (replay == NULL || !replay->projection_uploaded)
            display->gl.UniformMatrix4fv(s->projection_uniform, 1, GL_FALSE, s->projection);
        if (replay == NULL || !replay->modelview_uploaded)
            display->gl.UniformMatrix4fv(s->modelview_uniform, 1, GL_FALSE,
                                         s->modelview.column_major);
        if (replay != NULL)
            replay->projection_uploaded = replay->modelview_uploaded = true;
        /* Replay cannot change these inputs except through sampled texture clamps. */
        const bool reuse_fragment = replay != NULL && replay->fragment_uniforms &&
                                    replay->clamp_s == clamp_s && replay->clamp_t == clamp_t;
        if (!reuse_fragment) {
            display->gl.Uniform1i(s->textured_uniform, s->texture_enabled ? 1 : 0);
            display->gl.Uniform1i(s->alpha_uniform, s->alpha_test ? 1 : 0);
            display->gl.Uniform1i(s->clamp_s_uniform, clamp_s);
            display->gl.Uniform1i(s->clamp_t_uniform, clamp_t);
            display->gl.Uniform1f(s->alpha_reference_uniform,
                                  s->alpha_function_set ? s->alpha_reference : 0.1f);
            display->gl.Uniform1i(s->fog_enabled_uniform, s->fog_enabled ? 1 : 0);
            display->gl.Uniform1i(s->fog_mode_uniform, s->fog.mode);
            display->gl.Uniform1i(s->fog_distance_uniform, s->fog.distance_mode);
            display->gl.Uniform4fv(s->fog_color_uniform, 1, s->fog.color);
            display->gl.Uniform1f(s->fog_density_uniform, s->fog.density);
            display->gl.Uniform1f(s->fog_start_uniform, s->fog.start);
            display->gl.Uniform1f(s->fog_end_uniform, s->fog.end);
            if (replay != NULL) {
                replay->fragment_uniforms = true;
                replay->clamp_s = clamp_s;
                replay->clamp_t = clamp_t;
            }
        }
        if (!reuse_fragment || s->lighting_enabled) {
            /* Commands can change matrices and material values. Light settings
             * remain fixed within the closed replay. */
            const bool reuse_lights = s->lighting_enabled && replay != NULL && replay->drew &&
                                      !s->native_current_reentered;
            source_lighting_upload(display, normal_matrix, normal_scale, reuse_lights);
        }
        if (replay == NULL || !replay->drew)
            display->gl.ProvokingVertex(GL_LAST_VERTEX_CONVENTION);
        /* Preserve inherited blend/depth/viewport/scissor/cull/clear state. */
        display->gl.DrawArrays((GLenum)mode, 0, count);
        const mc_client_source_gpu_vertex *last = NULL;
        if (count > 0)
            last = entry != NULL ? &entry->last_vertex : &vertices[count - 1];
        source_attribute_batch_complete(s, attribute_profile, arrays, compiled, count, last);
        ok = gl_check(display, "source interleaved draw", error);
        if (ok) {
            display->frame_started = true;
            if (replay != NULL)
                replay->drew = true;
        }
    }
    free(storage);
    return ok;
}

bool mc_client_display_source_batch(mc_client_display_context_lease *lease, const void *buffer,
                                    const uint8_t *bytes, size_t size, int32_t count, int32_t mode,
                                    mc_client_display_error *error) {
    if (lease == NULL || buffer == NULL)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "source interleaved batch",
                    "actual context/buffer required", 0);
    mc_client_display *display = lease->display;
    if ((bytes == NULL && size != 0) || count < 0 || (size_t)count > size / 32u)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "source interleaved batch",
                    "invalid data/count", 0);
    if (!source_enter(display, "source interleaved batch", error))
        return false;
    mc_client_source_state *s = &display->source;
    bool ok;
    bool pointers_match = (s->arrays & ~s->pointers) == 0;
    static const size_t offsets[4] = {0, 12, 20, 24};
    for (unsigned i = 0; i < 4; ++i)
        if ((s->arrays & (1u << i)) != 0 &&
            (s->array_buffers[i] != buffer || s->array_contexts[i] != lease->generation ||
             s->array_offsets[i] != offsets[i]))
            pointers_match = false;
    if (!pointers_match) {
        ok = fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source client pointers",
                  "enabled array is expired, foreign or has a different layout", 0);
    } else if (s->compiling != NULL) {
        const size_t needed = (size_t)count * 32u;
        mc_client_source_command *command =
            source_append(display, SOURCE_COMMAND_DRAW, needed, error);
        ok = command != NULL;
        if (ok) {
            uint8_t *payload = (uint8_t *)(command + 1);
            command->value.draw = (mc_client_source_draw_command){.bytes = payload,
                                                                  .size = needed,
                                                                  .count = count,
                                                                  .mode = mode,
                                                                  .arrays = s->arrays};
            if (needed != 0)
                memcpy(payload, bytes, needed);
        }
    } else {
        mc_client_source_draw_command draw = {
            .bytes = bytes, .size = size, .count = count, .mode = mode, .arrays = s->arrays};
        ok = source_execute_batch(display, &draw, NULL, error);
    }
    return source_leave(display, ok, error);
}

static size_t source_list_page_count(size_t count) {
    return (count + SOURCE_LISTS_PER_PAGE - 1u) / SOURCE_LISTS_PER_PAGE;
}

static size_t source_list_page_size(const mc_client_display_list_range *range, size_t page) {
    const size_t remaining = (size_t)range->count - page * SOURCE_LISTS_PER_PAGE;
    return remaining < SOURCE_LISTS_PER_PAGE ? remaining : SOURCE_LISTS_PER_PAGE;
}

_Static_assert(_Alignof(mc_client_display_list_range) >= _Alignof(mc_client_source_list *),
               "range allocation aligns its trailing list page pointers");

static mc_client_source_list **source_list_pages(mc_client_display_list_range *range) {
    /* The page table starts after the header in the same allocation. */
    return (void *)(range + 1);
}

bool mc_client_display_lists_generate(mc_client_display *display, int32_t count,
                                      size_t max_commands, mc_client_display_list_range **out,
                                      int32_t *base, mc_client_display_error *error) {
    if (out == NULL || base == NULL)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "source list range", "null output",
                    0);
    if (!source_enter(display, "source list range", error))
        return false;
    source_material_vertices(&display->source);
    mc_client_source_state *s = &display->source;
    bool ok = false;
    if (count <= 0) {
        fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source list range",
             "nonpositive/GL-zero path", 0);
        goto done;
    }
    if (s->range_count >= SOURCE_RANGES || (uint32_t)count > INT32_MAX - s->next_list_base ||
        count > SOURCE_LIST_NAMES) {
        fail(error, MC_CLIENT_DISPLAY_LIMIT, "source list range",
             "context range/name/allocation limit", 0);
        goto done;
    }
    const size_t pages = source_list_page_count((size_t)count);
    mc_client_display_list_range *range =
        calloc(1, sizeof(*range) + pages * sizeof(mc_client_source_list *));
    if (range == NULL) {
        fail(error, MC_CLIENT_DISPLAY_ALLOCATION_FAILED, "source list range",
             "range allocation failed", 0);
        goto done;
    }
    range->display = display;
    range->base = (int32_t)s->next_list_base;
    range->count = count;
    range->max_commands = max_commands;
    range->next = s->ranges;
    s->ranges = range;
    s->next_list_base += (uint32_t)count;
    ++s->range_count;
    *base = range->base;
    *out = range;
    ok = true;
done:
    return source_leave(display, ok, error);
}

static bool source_range_contains(const mc_client_display_list_range *range, int32_t id) {
    return id >= range->base && id - range->base < range->count;
}

static mc_client_source_list *source_range_list(mc_client_display_list_range *range, int32_t id) {
    const size_t index = (size_t)(id - range->base);
    mc_client_source_list *page = source_list_pages(range)[index / SOURCE_LISTS_PER_PAGE];
    return page == NULL ? NULL : &page[index % SOURCE_LISTS_PER_PAGE];
}

static mc_client_display_list_range *source_find_range(mc_client_display *display, int32_t id) {
    for (mc_client_display_list_range *range = display->source.ranges; range != NULL;
         range = range->next)
        if (source_range_contains(range, id))
            return range;
    return NULL;
}

static mc_client_source_list *source_find_list(mc_client_display *display, int32_t id,
                                               mc_client_display_list_range **owner) {
    mc_client_display_list_range *range = source_find_range(display, id);
    if (owner != NULL)
        *owner = range;
    return range == NULL ? NULL : source_range_list(range, id);
}

bool mc_client_display_pending_list_identity(mc_client_display *display, int32_t id,
                                             const void **out) {
    if (display == NULL || out == NULL || display->source.active_calls != 0)
        return false;
    mc_client_source_list *list = source_find_list(display, id, NULL);
    if (list == NULL || list != display->source.compiling || !list->building ||
        list->pending == NULL)
        return false;
    *out = list->pending;
    return true;
}

static void source_retire_upper_sky_tail(mc_client_display *display) {
    mc_client_source_draw_command *tail = &display->upper_sky_tail;
    if (tail->bytes != NULL) {
        source_vertex_cache_invalidate(display, tail->bytes, tail->cache_slot_hint);
        free((void *)tail->bytes);
    }
    display->upper_sky_commands = NULL;
    *tail = (mc_client_source_draw_command){0};
}

static void source_free_commands(mc_client_display_list_range *range,
                                 mc_client_source_command *command) {
    if (command != NULL && command == range->display->upper_sky_commands)
        source_retire_upper_sky_tail(range->display);
    while (command != NULL) {
        mc_client_source_command *next = command->next;
        if (command->kind == SOURCE_COMMAND_DRAW)
            source_vertex_cache_invalidate(range->display, command->value.draw.bytes,
                                           command->value.draw.cache_slot_hint);
        range->display->source.command_bytes -= command->charge;
        --range->command_count;
        free(command);
        command = next;
    }
}

bool mc_client_display_lists_begin(mc_client_display *display, int32_t id,
                                   mc_client_display_error *error) {
    if (!source_enter(display, "source glNewList", error))
        return false;
    source_material_current(&display->source);
    bool ok = false;
    mc_client_display_list_range *range = NULL;
    mc_client_source_list *list = source_find_list(display, id, &range);
    if (display->source.compiling != NULL || range == NULL || (list != NULL && list->building)) {
        fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glNewList",
             "unregistered/interrupted/nested list path", 0);
    } else if (sizeof(mc_client_source_definition) >
               SOURCE_RETAINED_COMMAND_BYTES - display->source.command_bytes) {
        fail(error, MC_CLIENT_DISPLAY_LIMIT, "source glNewList", "pending definition byte limit",
             0);
    } else {
        mc_client_source_definition *pending = calloc(1, sizeof(*pending));
        if (pending == NULL)
            return source_leave(display,
                                fail(error, MC_CLIENT_DISPLAY_ALLOCATION_FAILED, "source glNewList",
                                     "pending definition allocation failed", 0),
                                error);
        if (list == NULL) {
            const size_t index = (size_t)(id - range->base);
            const size_t page_index = index / SOURCE_LISTS_PER_PAGE;
            mc_client_source_list *page =
                calloc(source_list_page_size(range, page_index), sizeof(*page));
            if (page == NULL) {
                free(pending);
                return source_leave(display,
                                    fail(error, MC_CLIENT_DISPLAY_ALLOCATION_FAILED,
                                         "source glNewList", "definition page allocation failed",
                                         0),
                                    error);
            }
            source_list_pages(range)[page_index] = page;
            list = &page[index % SOURCE_LISTS_PER_PAGE];
        }
        /* GL_COMPILE preserves the current definition until the matching
         * EndList. Old and pending commands both remain owned and charged. */
        list->pending = pending;
        display->source.command_bytes += sizeof(*pending);
        list->building = true;
        display->source.compiling = list;
        display->source.compiling_range = range;
        ok = true;
    }
    return source_leave(display, ok, error);
}

bool mc_client_display_lists_end(mc_client_display *display, mc_client_display_error *error) {
    if (!source_enter(display, "source glEndList", error))
        return false;
    source_material_vertices(&display->source);
    bool ok = false;
    if (display->source.compiling == NULL) {
        fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glEndList",
             "no source definition active", 0);
    } else {
        mc_client_source_list *list = display->source.compiling;
        mc_client_display_list_range *range = display->source.compiling_range;
        mc_client_source_definition *pending = list->pending;
        mc_client_source_command *old = list->first;
        list->first = pending->first;
        list->pending = NULL;
        list->defined = true;
        list->building = false;
        display->source.compiling = NULL;
        display->source.compiling_range = NULL;
        display->source.command_bytes -= sizeof(*pending);
        free(pending);
        source_free_commands(range, old);
        ok = true;
    }
    return source_leave(display, ok, error);
}

bool mc_client_display_source_color(mc_client_display *display, float r, float g, float b, float a,
                                    mc_client_display_error *error) {
    if (!source_enter(display, "source color", error))
        return false;
    const float color[4] = {r, g, b, a};
    bool ok = true;
    if (display->source.compiling != NULL) {
        mc_client_source_command *command = source_append(display, SOURCE_COMMAND_COLOR, 0, error);
        ok = command != NULL;
        if (ok)
            memcpy(command->value.vector, color, sizeof(color));
    } else {
        ok = source_material_profile_admit(display, false, "source color", error);
        if (ok)
            source_material_stage_color(&display->source, color);
    }
    return source_leave(display, ok, error);
}

bool mc_client_display_source_translate(mc_client_display *display, float x, float y, float z,
                                        mc_client_display_error *error) {
    if (!source_enter(display, "source matrix translation", error))
        return false;
    bool ok = true;
    if (display->source.compiling != NULL) {
        mc_client_source_command *command =
            source_append(display, SOURCE_COMMAND_TRANSLATE, 0, error);
        ok = command != NULL;
        if (ok) {
            command->value.vector[0] = x;
            command->value.vector[1] = y;
            command->value.vector[2] = z;
        }
    } else {
        ok = source_fp_admit("source matrix translation FP", error);
        if (ok)
            source_matrix_translate(&display->source, x, y, z);
    }
    return source_leave(display, ok, error);
}

bool mc_client_display_source_push(mc_client_display *display, mc_client_display_error *error) {
    if (!source_enter(display, "source matrix push", error))
        return false;
    const bool ok = display->source.compiling != NULL
                        ? source_append(display, SOURCE_COMMAND_PUSH, 0, error) != NULL
                        : source_matrix_push(&display->source, error);
    return source_leave(display, ok, error);
}

bool mc_client_display_source_pop(mc_client_display *display, mc_client_display_error *error) {
    if (!source_enter(display, "source matrix pop", error))
        return false;
    const bool ok = display->source.compiling != NULL
                        ? source_append(display, SOURCE_COMMAND_POP, 0, error) != NULL
                        : source_matrix_pop(&display->source, error);
    return source_leave(display, ok, error);
}

bool mc_client_display_source_texture_enable(mc_client_display *display, bool enabled,
                                             mc_client_display_error *error) {
    if (!source_enter(display, "source texture enable", error))
        return false;
    if (display->source.compiling != NULL)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source texture enable",
                                 "compiled enable path", 0),
                            error);
    if (display->source.texture_enabled != enabled)
        source_material_vertices(&display->source);
    display->source.texture_enabled = enabled;
    return source_leave(display, true, error);
}

bool mc_client_display_source_alpha_test(mc_client_display *display, bool enabled,
                                         mc_client_display_error *error) {
    if (!source_enter(display, "source alpha test", error))
        return false;
    if (display->source.compiling != NULL)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source alpha test",
                                 "compiled alpha path", 0),
                            error);
    if (display->source.alpha_test != enabled)
        source_material_vertices(&display->source);
    display->source.alpha_test = enabled;
    return source_leave(display, true, error);
}

bool mc_client_display_source_shade_model(mc_client_display *display, int32_t mode,
                                          mc_client_display_error *error) {
    if (!source_setting_enter(display, "source glShadeModel", error))
        return false;
    if (mode != GL_SMOOTH && mode != GL_FLAT)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glShadeModel",
                                 "only actual smooth/flat source modes are supported", 0),
                            error);
    /* The existing source shader already supplies smooth interpolation. */
    if (display->source.shade_flat != (mode == GL_FLAT))
        source_material_vertices(&display->source);
    display->source.shade_flat = mode == GL_FLAT;
    return source_leave(display, true, error);
}

bool mc_client_display_source_clear_depth(mc_client_display *display, double depth,
                                          mc_client_display_error *error) {
    if (!source_setting_enter(display, "source glClearDepth", error))
        return false;
    uint64_t bits;
    memcpy(&bits, &depth, sizeof(bits));
    if (bits != UINT64_C(0x3ff0000000000000) || display->gl.ClearDepth == NULL)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glClearDepth",
                                 "depth1 and actual function address required", 0),
                            error);
    if (!source_material_clear_depth(display, error))
        return source_leave(display, false, error);
    display->gl.ClearDepth(depth);
    return source_leave(display, true, error);
}

bool mc_client_display_source_depth_test(mc_client_display *display, bool enabled,
                                         mc_client_display_error *error) {
    if (!source_setting_enter(display, "source depth-test enable", error))
        return false;
    if ((enabled && display->gl.Enable == NULL) || (!enabled && display->gl.Disable == NULL))
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL,
                                 "source depth-test enable", "actual function address unavailable",
                                 0),
                            error);
    source_material_core_integer(display, GL_DEPTH_TEST, enabled ? GL_TRUE : GL_FALSE);
    if (enabled)
        display->gl.Enable(GL_DEPTH_TEST);
    else
        display->gl.Disable(GL_DEPTH_TEST);
    return source_leave(display, true, error);
}

bool mc_client_display_source_depth_function(mc_client_display *display, int32_t function,
                                             mc_client_display_error *error) {
    if (!source_setting_enter(display, "source glDepthFunc", error))
        return false;
    if ((function != GL_LEQUAL && function != GL_EQUAL) || display->gl.DepthFunc == NULL)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glDepthFunc",
                                 "LEQUAL/EQUAL and actual function address required", 0),
                            error);
    source_material_core_integer(display, GL_DEPTH_FUNC, function);
    display->gl.DepthFunc((GLenum)function);
    return source_leave(display, true, error);
}

bool mc_client_display_source_alpha_function(mc_client_display *display, int32_t function,
                                             float reference, mc_client_display_error *error) {
    if (!source_setting_enter(display, "source glAlphaFunc", error))
        return false;
    uint32_t bits;
    memcpy(&bits, &reference, sizeof(bits));
    if (function != GL_GREATER || (bits & UINT32_C(0x7fffffff)) >= UINT32_C(0x7f800000))
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glAlphaFunc",
                                 "finite GREATER alpha reference required", 0),
                            error);
    /* GL clamps the reference at the state store, before fragment comparison.
     * No program initialization, source draw or GL error query occurs here. */
    if (!display->source.alpha_function_set)
        source_material_vertices(&display->source);
    display->source.alpha_function_set = true;
    const uint32_t magnitude = bits & UINT32_C(0x7fffffff);
    display->source.alpha_reference = (bits & UINT32_C(0x80000000)) != 0 && magnitude != 0 ? 0.0f
                                      : magnitude > UINT32_C(0x3f800000)                   ? 1.0f
                                                                         : reference;
    return source_leave(display, true, error);
}

bool mc_client_display_source_cull_face(mc_client_display *display, int32_t mode,
                                        mc_client_display_error *error) {
    if (!source_setting_enter(display, "source glCullFace", error))
        return false;
    if (mode != GL_BACK || display->gl.CullFace == NULL)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glCullFace",
                                 "BACK and actual function address required", 0),
                            error);
    source_material_core_integer(display, GL_CULL_FACE_MODE, mode);
    display->gl.CullFace((GLenum)mode);
    return source_leave(display, true, error);
}

bool mc_client_display_source_matrix_mode(mc_client_display *display, int32_t mode,
                                          mc_client_display_error *error) {
    if (!source_setting_enter(display, "source glMatrixMode", error))
        return false;
    if (mode != GL_MODELVIEW && mode != GL_PROJECTION && mode != GL_TEXTURE)
        return source_leave(display,
                            fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, "source glMatrixMode",
                                 "MODELVIEW, PROJECTION or TEXTURE required", 0),
                            error);
    display->source.matrix_mode = mode;
    return source_leave(display, true, error);
}

bool mc_client_display_source_load_identity(mc_client_display *display,
                                            mc_client_display_error *error) {
    if (!source_setting_enter(display, "source glLoadIdentity", error))
        return false;
    const mc_client_modelview identity = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
    source_material_vertices(&display->source);
    source_matrix_store(&display->source, &identity);
    return source_leave(display, true, error);
}

static bool source_native_dispatch(const mc_client_display *display) {
    if (display->native_gl_generation == 0 ||
        display->native_gl_generation != display->native_context_generation)
        return false;
#define MC_SOURCE_NATIVE_GL(type, field, name)                                                     \
    if (display->gl.field != display->native_gl.field)                                             \
        return false;
    MC_CLIENT_GL_FUNCTIONS(MC_SOURCE_NATIVE_GL)
#undef MC_SOURCE_NATIVE_GL
    return true;
}

static bool source_native_debug_quiet(const mc_client_display *display) {
    return display->debug_output == SOURCE_DEBUG_ABSENT ||
           (display->debug_output == SOURCE_DEBUG_SWITCH && display->native_is_enabled != NULL &&
            display->native_is_enabled(GL_DEBUG_OUTPUT) == GL_FALSE);
}

static mc_client_source_draw_command *source_upper_sky_tail(mc_client_display *display,
                                                            const mc_client_source_command *first) {
    if (display->upper_sky_commands == first)
        return display->upper_sky_tail.bytes != NULL ? &display->upper_sky_tail : NULL;

    source_retire_upper_sky_tail(display);
    display->upper_sky_commands = first;
    if (first == NULL || first->next == NULL)
        return NULL;

    const unsigned vertex = 1u << MC_CLIENT_SOURCE_VERTEX_ARRAY;

    enum { vertex_limit = 1024, source_stride = 32 };

    int32_t vertices = 0;
    for (const mc_client_source_command *command = first; command != NULL;
         command = command->next) {
        if (command->kind != SOURCE_COMMAND_DRAW)
            return NULL;
        const mc_client_source_draw_command *draw = &command->value.draw;
        if (draw->mode != GL_TRIANGLES || draw->arrays != vertex || draw->count <= 0 ||
            draw->count % 3 != 0 || draw->count > vertex_limit - vertices ||
            (size_t)draw->count > draw->size / source_stride)
            return NULL;
        vertices += draw->count;
    }
    vertices -= first->value.draw.count;
    const size_t length = (size_t)vertices * source_stride;
    uint8_t *packed = malloc(length);
    if (packed == NULL)
        return NULL;

    uint8_t *next = packed;
    for (const mc_client_source_command *command = first->next; command != NULL;
         command = command->next) {
        const size_t size = (size_t)command->value.draw.count * source_stride;
        memcpy(next, command->value.draw.bytes, size);
        next += size;
    }
    display->upper_sky_tail = (mc_client_source_draw_command){
        .bytes = packed, .size = length, .count = vertices, .mode = GL_TRIANGLES, .arrays = vertex};
    return &display->upper_sky_tail;
}

#include "source_terrain_lists.inc"

typedef enum source_list_replay {
    SOURCE_REPLAY_ORDINARY,
    SOURCE_REPLAY_UPPER_SKY,
    SOURCE_REPLAY_TERRAIN
} source_list_replay;

static bool source_lists_execute(mc_client_display *display, const int32_t *ids, size_t count,
                                 const char *operation, source_list_replay mode,
                                 mc_client_display_error *error) {
    /* Native state is known only during this closed command replay. */
    source_replay_state replay = {0};
    display->source.native_current_reentered = false;
    bool ok = true;
    if (display->source.compiling != NULL) {
        ok = fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, operation, "compiled/nested-call path",
                  0);
        goto done;
    }
    /* Range ownership is stable until the entered replay returns. */
    mc_client_display_list_range *range = NULL;
    for (size_t i = 0; i < count && ok; ++i) {
        if (mode == SOURCE_REPLAY_TERRAIN && i == 1 && count >= 5 &&
            terrain_middle(display, ids + 1, count - 1, range, &replay, &ok, error)) {
            if (!ok)
                break;
            i = count - 1;
        }
        const int32_t id = ids[i];
        mc_client_source_list *list;
        if (range != NULL && source_range_contains(range, id))
            list = source_range_list(range, id);
        else
            list = source_find_list(display, id, count > 1 ? &range : NULL);
        if (list == NULL || !list->defined) {
            ok = fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, operation,
                      "undefined/deleted/unregistered name path", 0);
            break;
        }
        mc_client_source_command *command = list->first;
        if (mode == SOURCE_REPLAY_UPPER_SKY && !display->source.texture_enabled &&
            !display->source.lighting_enabled && source_native_dispatch(display)) {
            mc_client_source_draw_command *tail = source_upper_sky_tail(display, command);
            if (tail != NULL) {
                /* Keep the first draw's native setup and errors at their original frontier. */
                if (!source_execute_batch(display, &command->value.draw, &replay, error))
                    return false;
                command = command->next;
                if (!display->source.native_current_reentered &&
                    display->source.attribute_staging.flags == 0 &&
                    source_native_debug_quiet(display)) {
                    mc_client_display_error detail;
                    if (source_execute_batch(display, tail, &replay, &detail))
                        return true;
                    if (detail.status != MC_CLIENT_DISPLAY_ALLOCATION_FAILED) {
                        if (error != NULL)
                            *error = detail;
                        return false;
                    }
                    /* Conversion scratch refusal precedes drawing the tail. */
                    source_retire_upper_sky_tail(display);
                    display->upper_sky_commands = list->first;
                    replay = (source_replay_state){0};
                }
            }
        }
        for (; command != NULL && ok; command = command->next) {
            if (command->kind == SOURCE_COMMAND_COLOR) {
                ok = source_material_profile_admit(display, false, "source list color", error);
                if (ok)
                    source_material_stage_color(&display->source, command->value.vector);
            } else if (command->kind == SOURCE_COMMAND_TRANSLATE) {
                ok = source_fp_admit("source list matrix translation FP", error);
                if (ok) {
                    source_matrix_translate(&display->source, command->value.vector[0],
                                            command->value.vector[1], command->value.vector[2]);
                    source_replay_matrix_changed(&replay, &display->source);
                }
            } else if (command->kind == SOURCE_COMMAND_PUSH) {
                ok = source_matrix_push(&display->source, error);
            } else if (command->kind == SOURCE_COMMAND_POP) {
                ok = source_matrix_pop(&display->source, error);
                if (ok)
                    source_replay_matrix_changed(&replay, &display->source);
            } else if (command->kind == SOURCE_COMMAND_SCALE) {
                ok = source_fp_admit("source list matrix scale FP", error);
                if (ok) {
                    source_matrix_scale(&display->source, command->value.scale[0],
                                        command->value.scale[1], command->value.scale[2]);
                    source_replay_matrix_changed(&replay, &display->source);
                }
            } else if (command->kind == SOURCE_COMMAND_DRAW) {
                ok = source_execute_batch(display, &command->value.draw, &replay, error);
            } else {
                ok = fail(error, MC_CLIENT_DISPLAY_UNSUPPORTED_GL, operation,
                          "unrecognized native list command", 0);
            }
        }
    }
done:
    return ok;
}

static bool source_list_call(mc_client_display *display, int32_t id, bool upper_sky,
                             mc_client_display_error *error) {
    if (!source_enter(display, "source glCallList", error))
        return false;
    /* Compiled calls remain explicitly unsupported; no singular/plural
     * command is silently recorded as the other source operation. */
    if (display->source.compiling == NULL) {
        if (!source_material_profile_admit(display, false, "source glCallList", error))
            return source_leave(display, false, error);
        source_material_current(&display->source);
    }
    const source_list_replay mode = upper_sky ? SOURCE_REPLAY_UPPER_SKY : SOURCE_REPLAY_ORDINARY;
    const bool ok = source_lists_execute(display, &id, 1, "source glCallList", mode, error);
    return source_leave(display, ok, error);
}

bool mc_client_display_list_call(mc_client_display *display, int32_t id,
                                 mc_client_display_error *error) {
    return source_list_call(display, id, false, error);
}

bool mc_client_display_list_call_upper_sky(mc_client_display *display, int32_t id,
                                           mc_client_display_error *error) {
    return source_list_call(display, id, true, error);
}

static bool source_lists_call(mc_client_display *display, const int32_t *ids, size_t count,
                              source_list_replay mode, mc_client_display_error *error) {
    if (ids == NULL && count != 0)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "source glCallLists",
                    "null input span", 0);
    if (!source_enter(display, "source glCallLists", error))
        return false;
    /* The grouped program's first draw can stall llvmpipe well into play.
     * The existing source program replays the same lists in order. */
    if (mode == SOURCE_REPLAY_TERRAIN &&
        display->source.attribute_profile == SOURCE_ATTRIBUTE_PROFILE_MESA_LLVMPIPE)
        mode = SOURCE_REPLAY_ORDINARY;
    const bool ok = source_lists_execute(display, ids, count, "source glCallLists", mode, error);
    return source_leave(display, ok, error);
}

bool mc_client_display_lists_call(mc_client_display *display, const int32_t *ids, size_t count,
                                  mc_client_display_error *error) {
    return source_lists_call(display, ids, count, SOURCE_REPLAY_ORDINARY, error);
}

bool mc_client_display_terrain_lists_call(mc_client_display *display, const int32_t *ids,
                                          size_t count, mc_client_display_error *error) {
    return source_lists_call(display, ids, count, SOURCE_REPLAY_TERRAIN, error);
}

bool mc_client_display_lists_retire(mc_client_display_list_range **slot,
                                    mc_client_display_error *error) {
    if (slot == NULL)
        return fail(error, MC_CLIENT_DISPLAY_INVALID_ARGUMENT, "retire native source range",
                    "null slot", 0);
    mc_client_display_list_range *range = *slot;
    if (range == NULL)
        return success(error);
    mc_client_display *display = range->display;
    if (display->source.active_calls != 0)
        return fail(error, MC_CLIENT_DISPLAY_BUSY, "retire native source range",
                    "source call active", 0);
    if (display->source.compiling_range == range) {
        /* Native terminal abort, never a source successful glEndList. */
        display->source.compiling = NULL;
        display->source.compiling_range = NULL;
    }
    mc_client_display_list_range **link = &display->source.ranges;
    while (*link != range)
        link = &(*link)->next;
    *link = range->next;
    const size_t pages = source_list_page_count((size_t)range->count);
    for (size_t page_index = 0; page_index < pages; ++page_index) {
        mc_client_source_list *page = source_list_pages(range)[page_index];
        if (page == NULL)
            continue;
        const size_t count = source_list_page_size(range, page_index);
        for (size_t i = 0; i < count; ++i) {
            source_free_commands(range, page[i].first);
            if (page[i].pending != NULL) {
                source_free_commands(range, page[i].pending->first);
                display->source.command_bytes -= sizeof(*page[i].pending);
                free(page[i].pending);
            }
        }
        free(page);
    }
    --display->source.range_count;
    free(range);
    *slot = NULL;
    return success(error);
}

static void source_gpu_retire(mc_client_display *display, bool *ok,
                              mc_client_display_error *first) {
    mc_client_source_state *s = &display->source;
    terrain_retire(display, ok, first);
    source_vertex_cache_retire(display, ok, first);
    if (display->context_lost)
        return;
    if (s->vbo != 0) {
        display->gl.DeleteBuffers(1, &s->vbo);
        cleanup_check(display, "delete source VBO", ok, first);
    }
    if (!display->context_lost && s->vao != 0) {
        display->gl.DeleteVertexArrays(1, &s->vao);
        cleanup_check(display, "delete source VAO", ok, first);
    }
    if (!display->context_lost && s->program != 0) {
        display->gl.DeleteProgram(s->program);
        cleanup_check(display, "delete source program", ok, first);
    }
    if (!display->context_lost && s->vertex_shader != 0) {
        display->gl.DeleteShader(s->vertex_shader);
        cleanup_check(display, "delete source vertex shader", ok, first);
    }
    if (!display->context_lost && s->fragment_shader != 0) {
        display->gl.DeleteShader(s->fragment_shader);
        cleanup_check(display, "delete source fragment shader", ok, first);
    }
}
