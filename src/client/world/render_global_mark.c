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

/* The unsigned endpoint has already wrapped the one-block expansion.
 * Bias it into a nonnegative range before shifting by the section width. */
static inline int32_t section_coordinate(uint32_t block) {
    return (int32_t)((block - (uint32_t)INT32_MIN) >> 4u) + INT32_MIN / 16;
}

/* A shifted block coordinate cannot reach INT32_MIN for the remainder. */
static inline bool wrap_section(int32_t section, int32_t span, int32_t *out) {
    if (span == 0)
        return false;
    if (span > 0) {
        const uint32_t count = (uint32_t)span;
        if ((count & (count - 1u)) == 0) {
            *out = (int32_t)((uint32_t)section & (count - 1u));
            return true;
        }
        if ((uint32_t)section < count) {
            *out = section;
            return true;
        }
    }
    const int32_t remainder = section % span;
    *out = remainder < 0 ? mc_java_i32_add(remainder, span) : remainder;
    return true;
}

static mc_client_render_global_status mark(mc_client_render_global *o, int32_t first_x,
                                           int32_t first_y, int32_t first_z, int32_t last_x,
                                           int32_t last_y, int32_t last_z,
                                           mc_client_render_global_error *e, bool report_success) {
    if (o == NULL || e == NULL)
        return MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT;
    bool initialized = report_success;
    if (initialized)
        memset(e, 0, sizeof(*e));
    if (o->world_retiring)
        return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_BUSY,
                         "terminal RenderGlobal source marking", NULL, NULL, NULL, 0, true);
    /* Shifting the block coordinates leaves room for the final increment. */
    for (int32_t x = first_x; x <= last_x; ++x) {
        int32_t wrapped_x;
        if (!wrap_section(x, o->fields.p, &wrapped_x))
            return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY,
                             "actual n.a range integer remainder by zero", "n", "a", "(IIIIII)V",
                             68, false);
        for (int32_t y = first_y; y <= last_y; ++y) {
            int32_t wrapped_y;
            if (!wrap_section(y, o->fields.q, &wrapped_y))
                return mark_fail(e, initialized, MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY,
                                 "actual n.a range integer remainder by zero", "n", "a",
                                 "(IIIIII)V", 102, false);
            for (int32_t z = first_z; z <= last_z; ++z) {
                int32_t wrapped_z;
                if (!wrap_section(z, o->fields.r, &wrapped_z))
                    return mark_fail(e, initialized,
                                     MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY,
                                     "actual n.a range integer remainder by zero", "n", "a",
                                     "(IIIIII)V", 137, false);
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
        mark(owner, section_coordinate((uint32_t)x0 - 1u), section_coordinate((uint32_t)y0 - 1u),
             section_coordinate((uint32_t)z0 - 1u), section_coordinate((uint32_t)x1 + 1u),
             section_coordinate((uint32_t)y1 + 1u), section_coordinate((uint32_t)z1 + 1u), error,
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
