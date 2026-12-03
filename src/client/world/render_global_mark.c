#include "../render_engine/internal.h"
#include "source_chunk_renderer_internal.h"
#include <limits.h>
#include <string.h>

static mc_client_render_global_status
mark_fail(mc_client_render_global_error *error, bool initialized,
          mc_client_render_global_status status, const char *operation, const char *type,
          const char *method, const char *descriptor, unsigned int pc, bool native) {
    if (!initialized)
        memset(error, 0, sizeof(*error));
    return mc_render_global_source_fail(error, status, operation, type, method, descriptor, pc,
                                        native);
}

static mc_client_render_global_status mark(mc_client_render_global *o, int32_t x0, int32_t y0,
                                           int32_t z0, int32_t x1, int32_t y1, int32_t z1,
                                           mc_client_render_global_error *e, bool report_success) {
    if (o == NULL || e == NULL)
        return MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT;
    bool initialized = report_success;
    if (initialized)
        memset(e, 0, sizeof(*e));
    if (o->world_retiring)
        return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_BUSY,
                         "terminal RenderGlobal source marking", NULL, NULL, NULL, 0, true);
    const int32_t first_x = mc_java_i32_shr(x0, 4), first_y = mc_java_i32_shr(y0, 4),
                  first_z = mc_java_i32_shr(z0, 4);
    const int32_t last_x = mc_java_i32_shr(x1, 4), last_y = mc_java_i32_shr(y1, 4),
                  last_z = mc_java_i32_shr(z1, 4);
    /* Shifting the block coordinates leaves room for the final increment. */
    for (int32_t x = first_x; x <= last_x; ++x) {
        int32_t wrapped_x;
        if (!mc_java_i32_rem(x, o->fields.p, &wrapped_x))
            return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY,
                             "actual n.a range integer remainder by zero", "n", "a", "(IIIIII)V",
                             68, false);
        if (wrapped_x < 0)
            wrapped_x = mc_java_i32_add(wrapped_x, o->fields.p);
        for (int32_t y = first_y; y <= last_y; ++y) {
            int32_t wrapped_y;
            if (!mc_java_i32_rem(y, o->fields.q, &wrapped_y))
                return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY,
                                 "actual n.a range integer remainder by zero", "n", "a",
                                 "(IIIIII)V", 102, false);
            if (wrapped_y < 0)
                wrapped_y = mc_java_i32_add(wrapped_y, o->fields.q);
            for (int32_t z = first_z; z <= last_z; ++z) {
                int32_t wrapped_z;
                if (!mc_java_i32_rem(z, o->fields.r, &wrapped_z))
                    return mark_fail(e, initialized,
                                     MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY,
                                     "actual n.a range integer remainder by zero", "n", "a",
                                     "(IIIIII)V", 137, false);
                if (wrapped_z < 0)
                    wrapped_z = mc_java_i32_add(wrapped_z, o->fields.r);
                /* Unsigned arithmetic preserves the wrapped index bits. */
                const uint32_t index =
                    ((uint32_t)wrapped_z * (uint32_t)o->fields.q + (uint32_t)wrapped_y) *
                        (uint32_t)o->fields.p +
                    (uint32_t)wrapped_x;
                if (o->fields.o == NULL)
                    return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE,
                                     "actual n.o array receiver", "n", "a", "(IIIIII)V", 179,
                                     false);
                if (index > INT32_MAX || (size_t)index >= o->o_length)
                    return mark_fail(e, initialized,
                                     MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY,
                                     "actual n.o array index", "n", "a", "(IIIIII)V", 179, false);
                mc_client_source_dk *chunk = o->fields.o[index];
                if (chunk == NULL)
                    return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE,
                                     "actual DK.u range receiver", "n", "a", "(IIIIII)V", 184,
                                     false);
                if (chunk->owner != o)
                    return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT,
                                     "range DK belongs to another native owner", "n", "a",
                                     "(IIIIII)V", 184, true);
                if (!chunk->fields.u) {
                    if (!initialized) {
                        memset(e, 0, sizeof(*e));
                        initialized = true;
                    }
                    if (!mc_render_global_pointer_append(
                            o, o->fields.m, chunk,
                            (mc_client_graphics_site){"n", "a", "(IIIIII)V", 196}, e))
                        return e->status;
                    mc_source_dk_dirty(chunk);
                }
            }
        }
    }
    e->status = MC_CLIENT_RENDER_GLOBAL_OK;
    e->source_returned = true;
    return MC_CLIENT_RENDER_GLOBAL_OK;
}

static mc_client_render_global_status
mark_expanded(mc_client_render_global *owner, int32_t x0, int32_t y0, int32_t z0, int32_t x1,
              int32_t y1, int32_t z1, mc_client_render_global_error *error, const char *descriptor,
              const char *method, bool report_success) {
    const mc_client_render_global_status status =
        mark(owner, mc_java_i32_sub(x0, 1), mc_java_i32_sub(y0, 1), mc_java_i32_sub(z0, 1),
             mc_java_i32_add(x1, 1), mc_java_i32_add(y1, 1), mc_java_i32_add(z1, 1), error,
             report_success);
    if (status != MC_CLIENT_RENDER_GLOBAL_OK &&
        status != MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT && error != NULL)
        error->parent = (mc_client_graphics_site){"n", method, descriptor, 19};
    return status;
}

mc_client_render_global_status mc_render_global_mark_cell(mc_client_render_global *owner, int32_t x,
                                                          int32_t y, int32_t z,
                                                          mc_client_render_global_error *error) {
    return mark_expanded(owner, x, y, z, x, y, z, error, "(III)V", "a", true);
}

mc_client_render_global_status mc_render_global_mark_range(mc_client_render_global *owner,
                                                           int32_t x0, int32_t y0, int32_t z0,
                                                           int32_t x1, int32_t y1, int32_t z1,
                                                           mc_client_render_global_error *error) {
    return mark_expanded(owner, x0, y0, z0, x1, y1, z1, error, "(IIIIII)V", "b", true);
}

void mc_render_global_mark_access(mc_client_render_global *owner, int32_t x0, int32_t y0,
                                  int32_t z0, int32_t x1, int32_t y1, int32_t z1, bool range,
                                  mc_client_render_global_error *error) {
    (void)mark_expanded(owner, x0, y0, z0, x1, y1, z1, error, range ? "(IIIIII)V" : "(III)V",
                        range ? "b" : "a", false);
}
