#ifndef MC_CLIENT_RENDER_ENGINE_NW_INTERNAL_H
#define MC_CLIENT_RENDER_ENGINE_NW_INTERNAL_H
#include "nw.h"

enum { MC_NW_BUFFER_WORDS = 2097152 };

typedef struct mc_client_nw_namespace {
    mc_client_render_engine_phase phase;
    bool b, c;
    mc_client_tessellator *a; /* Actual mutable Source static field. */
    /* Immutable native successful allocation occurrence, independent of a.
     * The class namespace owns its lifetime, without a counted owner cycle. */
    mc_client_tessellator *published;
    mc_client_tessellator *candidate; /* Only a failed/in-progress constructor. */
    mc_client_render_engine_options options;
    mc_client_graphics_error failure;
} mc_client_nw_namespace;

struct mc_client_tessellator {
    mc_client_render_engine_classes *classes; /* borrowed from sole class owner */
    mc_client_render_arena arena;
    mc_client_nw_fields fields;
    int32_t last_store_pc;
    bool active;
};

/* The caller must hold the exact scene's class owner for the duration of this
 * call. The scene lease prevents context cleanup during these no-draw calls.
 * An optional flag belongs to this error record and starts false. The caller
 * clears the flag whenever it gives the record to another operation. Only a
 * successful scene borrow certifies that the record is still empty. */
bool mc_client_nw_color_float_in_scene(mc_client_tessellator *o, float r, float g, float b,
                                       const mc_client_render_engine_classes *scene_classes,
                                       mc_client_graphics_error *e, bool *error_clear);
bool mc_client_nw_vertex_uv_in_scene(mc_client_tessellator *o, double x, double y, double z,
                                     double u, double v,
                                     const mc_client_render_engine_classes *scene_classes,
                                     mc_client_graphics_error *e, bool *error_clear);

/* After a successful check, append immediately with no intervening calls
 * that can change the receiver or floating-point controls. The caller holds
 * the scene lease and evaluates only the coordinates before appending. */
typedef struct mc_client_nw_uv_vertex {
    double x, y, z, u, v;
} mc_client_nw_uv_vertex;

bool mc_client_nw_quad_uv_can_append(const mc_client_tessellator *o,
                                     const mc_client_render_engine_classes *scene_classes);
void mc_client_nw_quad_uv_append(mc_client_tessellator *o, const mc_client_nw_uv_vertex vertices[4],
                                 mc_client_graphics_error *e, bool *error_clear);
#endif
