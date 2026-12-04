/* Warm terrain lists share vertex storage while retaining their source definitions. */
enum {
    TERRAIN_SLOTS = 256,
    TERRAIN_VERTICES = 2048,
    TERRAIN_UBO_RANGES = 8,
    TERRAIN_COPY_LIMIT = 8
};

_Static_assert(TERRAIN_SLOTS == 256 && TERRAIN_VERTICES == 1 << 11,
               "the terrain shader selects the same fixed vertex slots");
_Static_assert(sizeof(mc_client_modelview) == 16 * sizeof(float),
               "terrain matrices match the uniform buffer layout");
// clang-format off
#define TERRAIN_UNIFORMS(X)                   \
    X(projection, "projection")              \
    X(texture, "textureMatrix")              \
    X(texture_active, "textureMatrixActive") \
    X(textured, "textured")                   \
    X(clamp_s, "legacyClampS")                \
    X(clamp_t, "legacyClampT")                \
    X(alpha, "alphaTest")                     \
    X(alpha_ref, "alphaReference")           \
    X(fog, "fogEnabled")                      \
    X(fog_mode, "fogMode")                    \
    X(fog_distance, "fogDistance")           \
    X(fog_color, "fogColor")                  \
    X(fog_density, "fogDensity")              \
    X(fog_start, "fogStart")                  \
    X(fog_end, "fogEnd")                      \
    X(flat, "flatShading")
// clang-format on

typedef struct terrain_slot {
    uint64_t revision;
    uint16_t cache_index;
} terrain_slot;

struct source_terrain_list_cache {
    PFNGLMULTIDRAWARRAYSPROC MultiDrawArrays;
    PFNGLCOPYBUFFERSUBDATAPROC CopyBufferSubData;
    PFNGLGETUNIFORMBLOCKINDEXPROC GetUniformBlockIndex;
    PFNGLUNIFORMBLOCKBINDINGPROC UniformBlockBinding;
    PFNGLGETINTEGERI_VPROC GetIntegeri_v;
    PFNGLBINDBUFFERRANGEPROC BindBufferRange;
    PFNGLBINDBUFFERBASEPROC BindBufferBase;
    GLuint vao, vbo, ubo, program;
#define TERRAIN_FIELD(field, uniform_name) GLint field;
    TERRAIN_UNIFORMS(TERRAIN_FIELD)
#undef TERRAIN_FIELD
    size_t next_slot, uniform_stride, uniform_offset, uniform_uses;
    bool failed, uniform_ready;
    terrain_slot slots[TERRAIN_SLOTS];
    uint16_t slots_by_cache[SOURCE_CACHE_SLOTS];
    mc_client_modelview matrices[TERRAIN_SLOTS];
    uint64_t batches, atlas_uploads;
};

typedef struct terrain_draw {
    const mc_client_source_command *first;
    const mc_client_source_draw_command *draw;
    source_cached_vertices *cached;
    unsigned slot;
} terrain_draw;

static void terrain_retire(mc_client_display *display, bool *ok, mc_client_display_error *first) {
    source_terrain_list_cache *terrain = display->terrain_lists;
    if (terrain == NULL || display->context_lost)
        return;
    if (terrain->vao != 0) {
        display->gl.DeleteVertexArrays(1, &terrain->vao);
        cleanup_check(display, "delete terrain list VAO", ok, first);
    }
    if (!display->context_lost && terrain->vbo != 0) {
        display->gl.DeleteBuffers(1, &terrain->vbo);
        cleanup_check(display, "delete terrain list VBO", ok, first);
    }
    if (!display->context_lost && terrain->ubo != 0) {
        display->gl.DeleteBuffers(1, &terrain->ubo);
        cleanup_check(display, "delete terrain matrix buffer", ok, first);
    }
    if (!display->context_lost && terrain->program != 0) {
        display->gl.DeleteProgram(terrain->program);
        cleanup_check(display, "delete terrain list program", ok, first);
    }
}

static bool terrain_program(mc_client_display *display, source_terrain_list_cache *terrain,
                            mc_client_display_error *error) {
    const mc_client_gl *gl = &display->gl;
    const char insertion[] =
        "layout(std140) uniform TerrainMatrices{mat4 terrainModelview[256];};\n";
    const char old[] = "modelview*vec4(position,1.0)";
    const char new[] = "terrainModelview[gl_VertexID >> 11]*vec4(position,1.0)";
    const char *begin = strchr(source_vertex_shader, '\n');
    const char *replace = strstr(source_vertex_shader, old);
    if (begin == NULL || replace == NULL || begin >= replace)
        return false;
    ++begin;
    char variant[sizeof(source_vertex_shader) + sizeof(insertion) + sizeof(new)];
    const int n = snprintf(variant, sizeof(variant), "%.*s%s%.*s%s%s",
                           (int)(begin - source_vertex_shader), source_vertex_shader, insertion,
                           (int)(replace - begin), begin, new, replace + sizeof(old) - 1u);
    if (n < 0 || (size_t)n >= sizeof(variant))
        return false;
    GLuint vertex = 0;
    bool ok = shader(display, GL_VERTEX_SHADER, variant, &vertex, error);
    if (ok) {
        terrain->program = gl->CreateProgram();
        ok = gl_check(display, "create terrain list program", error) && terrain->program != 0;
    }
    GLint linked = GL_FALSE;
    if (ok) {
        gl->AttachShader(terrain->program, vertex);
        gl->AttachShader(terrain->program, display->source.fragment_shader);
        gl->LinkProgram(terrain->program);
        gl->GetProgramiv(terrain->program, GL_LINK_STATUS, &linked);
        ok = gl_check(display, "link terrain list program", error) && linked == GL_TRUE;
    }
    if (!display->context_lost && vertex != 0) {
        gl->DeleteShader(vertex);
        const bool clean = gl_check(display, "retire terrain vertex shader", error);
        ok = ok && clean;
    }
    if (!ok)
        return false;
    const GLuint block = terrain->GetUniformBlockIndex(terrain->program, "TerrainMatrices");
    if (block == GL_INVALID_INDEX)
        return false;
    terrain->UniformBlockBinding(terrain->program, block, 0);
#define TERRAIN_LOOKUP(field, uniform_name)                                                        \
    terrain->field = gl->GetUniformLocation(terrain->program, uniform_name);
    TERRAIN_UNIFORMS(TERRAIN_LOOKUP)
#undef TERRAIN_LOOKUP
    return gl_check(display, "terrain list program uniforms", error);
}

static source_terrain_list_cache *terrain_open(mc_client_display *display,
                                               const source_replay_state *replay,
                                               mc_client_display_error *error) {
    if (display->terrain_lists != NULL)
        return display->terrain_lists->failed ? NULL : display->terrain_lists;
    source_terrain_list_cache *terrain = calloc(1, sizeof(*terrain));
    if (terrain == NULL)
        return NULL;
    display->terrain_lists = terrain;
    terrain->failed = true;
#define TERRAIN_LOAD(type, field)                                                                  \
    terrain->field = (type)SDL_GL_GetProcAddress("gl" #field);                                     \
    if (terrain->field == NULL)                                                                    \
    return NULL
    TERRAIN_LOAD(PFNGLMULTIDRAWARRAYSPROC, MultiDrawArrays);
    TERRAIN_LOAD(PFNGLCOPYBUFFERSUBDATAPROC, CopyBufferSubData);
    TERRAIN_LOAD(PFNGLGETUNIFORMBLOCKINDEXPROC, GetUniformBlockIndex);
    TERRAIN_LOAD(PFNGLUNIFORMBLOCKBINDINGPROC, UniformBlockBinding);
    TERRAIN_LOAD(PFNGLGETINTEGERI_VPROC, GetIntegeri_v);
    TERRAIN_LOAD(PFNGLBINDBUFFERRANGEPROC, BindBufferRange);
    TERRAIN_LOAD(PFNGLBINDBUFFERBASEPROC, BindBufferBase);
#undef TERRAIN_LOAD
    GLint limit = 0, alignment = 0, previous = 0;
    const mc_client_gl *gl = &display->gl;
    gl->GetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE, &limit);
    gl->GetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &alignment);
    gl->GetIntegerv(GL_UNIFORM_BUFFER_BINDING, &previous);
    if (!gl_check(display, "terrain uniform buffer capabilities", error) ||
        limit < (GLint)sizeof(terrain->matrices) || alignment <= 0 || alignment > 65536 ||
        !terrain_program(display, terrain, error))
        return NULL;
    const size_t align = (size_t)alignment;
    terrain->uniform_stride = (sizeof(terrain->matrices) + align - 1u) / align * align;
    gl->GenVertexArrays(1, &terrain->vao);
    gl->GenBuffers(1, &terrain->vbo);
    gl->GenBuffers(1, &terrain->ubo);
    if (!gl_check(display, "create terrain list storage", error) || terrain->vao == 0 ||
        terrain->vbo == 0 || terrain->ubo == 0)
        return NULL;
    gl->BindVertexArray(terrain->vao);
    gl->BindBuffer(GL_ARRAY_BUFFER, terrain->vbo);
    gl->BufferData(GL_ARRAY_BUFFER, TERRAIN_SLOTS * TERRAIN_VERTICES * SOURCE_CACHE_VERTEX_BYTES,
                   NULL, GL_STATIC_COPY);
    source_gpu_vertex_prefix_layout(display, SOURCE_CACHE_VERTEX_BYTES);
    gl->BindBuffer(GL_UNIFORM_BUFFER, terrain->ubo);
    gl->BufferData(GL_UNIFORM_BUFFER, (GLsizeiptr)(terrain->uniform_stride * TERRAIN_UBO_RANGES),
                   NULL, GL_STREAM_DRAW);
    gl->BindBuffer(GL_UNIFORM_BUFFER, (GLuint)previous);
    gl->BindVertexArray(replay->vao);
    gl->BindBuffer(GL_ARRAY_BUFFER, replay->vbo);
    terrain->failed = !gl_check(display, "allocate terrain list storage", error);
    return terrain->failed ? NULL : terrain;
}

static const mc_client_source_draw_command *terrain_draw_at(const mc_client_source_command *node) {
    const mc_client_source_command_kind prefix[] = {SOURCE_COMMAND_PUSH, SOURCE_COMMAND_TRANSLATE,
                                                    SOURCE_COMMAND_TRANSLATE, SOURCE_COMMAND_SCALE,
                                                    SOURCE_COMMAND_TRANSLATE};
    for (size_t i = 0; i < sizeof(prefix) / sizeof(prefix[0]); ++i) {
        if (node == NULL || node->kind != prefix[i])
            return NULL;
        node = node->next;
    }
    if (node == NULL || node->kind != SOURCE_COMMAND_DRAW || node->next == NULL ||
        node->next->kind != SOURCE_COMMAND_POP || node->next->next != NULL)
        return NULL;
    const mc_client_source_draw_command *draw = &node->value.draw;
    const unsigned terrain_arrays = (1u << MC_CLIENT_SOURCE_VERTEX_ARRAY) |
                                    (1u << MC_CLIENT_SOURCE_UV_ARRAY) |
                                    (1u << MC_CLIENT_SOURCE_COLOR_ARRAY);
    if (draw->mode != GL_TRIANGLES || draw->arrays != terrain_arrays ||
        draw->count < SOURCE_CACHE_MIN_VERTICES || draw->count > TERRAIN_VERTICES ||
        draw->count % 3 != 0 || (size_t)draw->count > draw->size / 32u)
        return NULL;
    return draw;
}

static bool terrain_collect(mc_client_display *display, const int32_t *ids, size_t count,
                            mc_client_display_list_range *range, terrain_draw *draws,
                            mc_client_source_attribute_profile profile) {
    source_vertex_cache *cache = display->source_cache;
    if (cache == NULL || cache->upload_revision == UINT64_MAX)
        return false;
    for (size_t i = 0; i < count; ++i) {
        mc_client_source_list *list = NULL;
        if (range != NULL && source_range_contains(range, ids[i]))
            list = source_range_list(range, ids[i]);
        else
            list = source_find_list(display, ids[i], &range);
        if (list == NULL || !list->defined)
            return false;
        const mc_client_source_draw_command *draw = terrain_draw_at(list->first);
        if (draw == NULL)
            return false;
        source_cached_vertices *cached =
            source_vertex_cache_resident(cache, draw->bytes, draw->cache_slot_hint);
        if (cached == NULL || cached->upload_revision == 0 ||
            cached->bytes != (size_t)draw->count * SOURCE_CACHE_VERTEX_BYTES ||
            !source_vertex_cache_matches(cached, draw->bytes, display->native_context_generation,
                                         profile, NULL, display->source.fog.normal))
            return false;
        draws[i] = (terrain_draw){list->first, draw, cached, TERRAIN_SLOTS};
    }
    return true;
}

typedef enum terrain_copy_status {
    TERRAIN_COPY_READY,
    TERRAIN_COPY_PENDING,
    TERRAIN_COPY_FAILED
} terrain_copy_status;

static terrain_copy_status terrain_copy_atlas(mc_client_display *display,
                                              source_terrain_list_cache *terrain,
                                              terrain_draw *draws, size_t count,
                                              mc_client_display_error *error) {
    const mc_client_gl *gl = &display->gl;
    const source_cached_vertices *slots = display->source_cache->slots;
    bool used[TERRAIN_SLOTS] = {0};
    bool copies = false;
    for (size_t i = 0; i < count; ++i) {
        const size_t key = (size_t)(draws[i].cached - slots);
        const uint16_t hint = terrain->slots_by_cache[key];
        if (hint != 0 && terrain->slots[hint - 1u].revision == draws[i].cached->upload_revision) {
            draws[i].slot = hint - 1u;
            used[draws[i].slot] = true;
        } else {
            copies = true;
        }
    }
    if (!copies)
        return TERRAIN_COPY_READY;

    GLint read = 0, write = 0;
    gl->GetIntegerv(GL_COPY_READ_BUFFER_BINDING, &read);
    gl->GetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &write);
    gl->BindBuffer(GL_COPY_WRITE_BUFFER, terrain->vbo);
    bool ok = gl_check(display, "bind terrain list copy targets", error);
    bool pending = false;
    unsigned copied = 0;
    for (size_t i = 0; i < count && ok; ++i) {
        if (draws[i].slot != TERRAIN_SLOTS)
            continue;
        const size_t key = (size_t)(draws[i].cached - slots);
        const uint16_t hint = terrain->slots_by_cache[key];
        if (hint != 0 && terrain->slots[hint - 1u].revision == draws[i].cached->upload_revision) {
            draws[i].slot = hint - 1u;
            continue;
        }
        /* Spread residency changes across calls when the camera exposes new geometry. */
        if (copied == TERRAIN_COPY_LIMIT) {
            pending = true;
            break;
        }
        size_t slot = terrain->next_slot;
        while (used[slot])
            slot = (slot + 1u) % TERRAIN_SLOTS;
        terrain->next_slot = (slot + 1u) % TERRAIN_SLOTS;
        if (terrain->slots[slot].revision != 0 &&
            terrain->slots_by_cache[terrain->slots[slot].cache_index] == slot + 1u)
            terrain->slots_by_cache[terrain->slots[slot].cache_index] = 0;
        terrain->slots[slot].revision = 0;
        gl->BindBuffer(GL_COPY_READ_BUFFER, draws[i].cached->vbo);
        terrain->CopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, 0,
                                   (GLintptr)(slot * TERRAIN_VERTICES * SOURCE_CACHE_VERTEX_BYTES),
                                   (GLsizeiptr)draws[i].cached->bytes);
        ok = gl_check(display, "copy warm terrain list", error);
        if (ok) {
            terrain->slots[slot] = (terrain_slot){draws[i].cached->upload_revision, (uint16_t)key};
            terrain->slots_by_cache[key] = (uint16_t)(slot + 1u);
            draws[i].slot = (unsigned)slot;
            used[slot] = true;
            ++copied;
            ++terrain->atlas_uploads;
        }
    }
    if (!display->context_lost) {
        gl->BindBuffer(GL_COPY_READ_BUFFER, (GLuint)read);
        gl->BindBuffer(GL_COPY_WRITE_BUFFER, (GLuint)write);
        ok = gl_check(display, "restore terrain list copy targets", error) && ok;
    }
    if (!ok)
        return TERRAIN_COPY_FAILED;
    return pending ? TERRAIN_COPY_PENDING : TERRAIN_COPY_READY;
}

static void terrain_set_uniforms(mc_client_display *display, source_terrain_list_cache *terrain,
                                 const source_replay_state *replay) {
    const mc_client_gl *g = &display->gl;
    const mc_client_source_state *s = &display->source;
    g->UniformMatrix4fv(terrain->projection, 1, GL_FALSE, s->projection);
    g->UniformMatrix4fv(terrain->texture, 1, GL_FALSE, s->texture_matrix.column_major);
    g->Uniform1i(terrain->texture_active, s->texture_matrix_active ? 1 : 0);
    g->Uniform1i(terrain->textured, s->texture_enabled ? 1 : 0);
    g->Uniform1i(terrain->clamp_s, replay->clamp_s);
    g->Uniform1i(terrain->clamp_t, replay->clamp_t);
    g->Uniform1i(terrain->alpha, s->alpha_test ? 1 : 0);
    g->Uniform1f(terrain->alpha_ref, s->alpha_function_set ? s->alpha_reference : 0.1f);
    g->Uniform1i(terrain->fog, s->fog_enabled ? 1 : 0);
    g->Uniform1i(terrain->fog_mode, s->fog.mode);
    g->Uniform1i(terrain->fog_distance, s->fog.distance_mode);
    g->Uniform4fv(terrain->fog_color, 1, s->fog.color);
    g->Uniform1f(terrain->fog_density, s->fog.density);
    g->Uniform1f(terrain->fog_start, s->fog.start);
    g->Uniform1f(terrain->fog_end, s->fog.end);
    g->Uniform1i(terrain->flat, s->shade_flat ? 1 : 0);
}

/* The ordinary first list established all state. The ordinary final list
 * will leave the original model-view uniform, stack and cache binding. */
static bool terrain_middle(mc_client_display *display, const int32_t *ids, size_t count,
                           mc_client_display_list_range *range, source_replay_state *replay,
                           bool *ok, mc_client_display_error *error) {
    mc_client_source_state *s = &display->source;
    const unsigned before = _mm_getcsr();
    if (count > TERRAIN_SLOTS || count < 4 || !replay->drew || replay->vao == 0 ||
        replay->vbo == 0 || !replay->fragment_uniforms ||
        (s->texture_enabled && !replay->texture_sampled) || s->lighting_enabled ||
        s->matrix_mode != GL_MODELVIEW || s->depth >= SOURCE_MATRIX_DEPTH ||
        s->attribute_staging.flags != 0 || s->native_current_reentered ||
        display->active_query != NULL || (before & 0xffc0u) != 0x1f80u ||
        !source_native_dispatch(display) || !source_native_debug_quiet(display) ||
        s->vbo_capacity_uncertain)
        return false;

    const mc_client_source_attribute_profile profile = source_attribute_profile_for(display);
    if (profile == SOURCE_ATTRIBUTE_PROFILE_UNKNOWN)
        return false;
    terrain_draw draws[TERRAIN_SLOTS];
    if (!terrain_collect(display, ids, count, range, draws, profile))
        return false;

    --count; /* The validated last list executes normally. */
    mc_client_display_error trial = {0};
    source_terrain_list_cache *terrain = terrain_open(display, replay, &trial);
    if (terrain == NULL)
        goto fallback;
    const terrain_copy_status copied = terrain_copy_atlas(display, terrain, draws, count, &trial);
    if (copied != TERRAIN_COPY_READY) {
        terrain->failed = copied == TERRAIN_COPY_FAILED;
        goto fallback;
    }
    const mc_client_gl *g = &display->gl;
    GLint previous = 0, previous_indexed = 0;
    g->GetIntegerv(GL_UNIFORM_BUFFER_BINDING, &previous);
    terrain->GetIntegeri_v(GL_UNIFORM_BUFFER_BINDING, 0, &previous_indexed);
    if (!gl_check(display, "query terrain matrix binding", &trial) || previous_indexed != 0)
        goto fallback;
    GLint first[TERRAIN_SLOTS];
    GLsizei vertices[TERRAIN_SLOTS];
    bool matrix_changed = false;
    for (size_t i = 0; i < count; ++i) {
        const mc_client_source_command *pos = draws[i].first->next;
        mc_client_modelview matrix = s->modelview;
        source_translate_values(&matrix, pos->value.vector[0], pos->value.vector[1],
                                pos->value.vector[2]);
        pos = pos->next;
        source_translate_values(&matrix, pos->value.vector[0], pos->value.vector[1],
                                pos->value.vector[2]);
        pos = pos->next;
        source_scale_values(&matrix, pos->value.scale[0], pos->value.scale[1], pos->value.scale[2]);
        pos = pos->next;
        source_translate_values(&matrix, pos->value.vector[0], pos->value.vector[1],
                                pos->value.vector[2]);
        const unsigned slot = draws[i].slot;
        if (memcmp(&terrain->matrices[slot], &matrix, sizeof(matrix)) != 0) {
            terrain->matrices[slot] = matrix;
            matrix_changed = true;
        }
        first[i] = (GLint)(slot * TERRAIN_VERTICES);
        vertices[i] = draws[i].draw->count;
    }
    if (matrix_changed || !terrain->uniform_ready) {
        const size_t offset =
            terrain->uniform_stride * (terrain->uniform_uses++ % TERRAIN_UBO_RANGES);
        g->BindBuffer(GL_UNIFORM_BUFFER, terrain->ubo);
        g->BufferSubData(GL_UNIFORM_BUFFER, (GLintptr)offset, sizeof(terrain->matrices),
                         terrain->matrices);
        terrain->uniform_ready = gl_check(display, "upload terrain matrix table", &trial);
        terrain->uniform_offset = offset;
        if (!terrain->uniform_ready) {
            terrain->failed = true;
            g->BindBuffer(GL_UNIFORM_BUFFER, (GLuint)previous);
            (void)gl_check(display, "restore terrain matrix binding", &trial);
            goto fallback;
        }
    }
    terrain->BindBufferRange(GL_UNIFORM_BUFFER, 0, terrain->ubo, (GLintptr)terrain->uniform_offset,
                             sizeof(terrain->matrices));
    g->UseProgram(terrain->program);
    terrain_set_uniforms(display, terrain, replay);
    g->BindVertexArray(terrain->vao);
    const bool ready = gl_check(display, "prepare terrain list replay", &trial);
    if (ready) {
        terrain->MultiDrawArrays(GL_TRIANGLES, first, vertices, (GLsizei)count);
        ++terrain->batches;
        for (size_t i = 0; i < count; ++i)
            source_vertex_cache_touch(display->source_cache, draws[i].cached);
        source_attribute_batch_complete(s, profile, draws[count - 1].draw->arrays, true,
                                        draws[count - 1].draw->count,
                                        &draws[count - 1].cached->last_vertex);
        s->stack[s->depth] = s->modelview;
        s->matrix_changed_since_push[0] = true;
        *ok = gl_check(display, "source interleaved draw", error);
    }
    if (!display->context_lost) {
        terrain->BindBufferBase(GL_UNIFORM_BUFFER, 0, 0);
        g->BindBuffer(GL_UNIFORM_BUFFER, (GLuint)previous);
        g->UseProgram(s->program);
        g->BindVertexArray(replay->vao);
        const bool restored = gl_check(display, "restore source replay bindings", &trial);
        if (ready && !restored && *ok) {
            if (error != NULL)
                *error = trial;
            *ok = false;
        }
    }
    if (ready)
        return true;
    terrain->failed = true;

fallback:
    _mm_setcsr(before);
    if (display->context_lost) {
        if (error != NULL)
            *error = trial;
        *ok = false;
        return true;
    }
    return false;
}

#undef TERRAIN_UNIFORMS
