#ifndef MC_CLIENT_WORLD_RENDER_GLOBAL_INTERNAL_H
#define MC_CLIENT_WORLD_RENDER_GLOBAL_INTERNAL_H

#include "../display/occlusion.h"
#include "../render/cx.h"
#include "../render_engine/ge.h"
#include "../render_engine/nw.h"
#include "mc/client/render/manager/manager.h"
#include "mc/client/render/tile_entity_renderer/tile_entity_renderer.h"
#include "mc/client/sound/sound.h"
#include "mc/client/world/render_global.h"
#include "mc/core/java/java.h"
#include "mc/core/math/classes.h"
#include "mc/entity/bounds/bounds.h"

typedef struct mc_render_global_access mc_render_global_access;
typedef struct mc_render_global_cv mc_render_global_cv;

typedef struct mc_render_global_tile_occurrence {
    struct mc_render_global_tile_occurrence *next;
    mc_client_render_list *list;
    mc_tile_entity *tile;
    size_t index;
    bool active;
} mc_render_global_tile_occurrence;
typedef struct mc_client_image_download_error mc_client_image_download_error;
typedef struct mc_client_image_buffer_error mc_client_image_buffer_error;
typedef struct mc_client_manager_draw_error mc_client_manager_draw_error;
typedef struct mc_client_tile_renderer_draw_error mc_client_tile_renderer_draw_error;

struct mc_client_render_global_error {
    mc_client_render_global_status status;
    const char *operation, *source_class, *source_method, *source_descriptor;
    unsigned int source_pc, enclosing_pc;
    bool native_policy, source_returned;
    mc_client_render_engine_status classes;
    mc_client_graphics_error graphics, cleanup_graphics;
    mc_client_cx_error cx;
    mc_client_display_error display, cleanup_display;
    mc_client_graphics_site ancestor, parent, child;
    mc_world_storage_error world;
    mc_client_manager_error manager;
    mc_client_model_error model;
    mc_entity_bounds_error bounds;
    mc_registry_error registry;
    mc_sound_error sound;
    mc_entity_error entity;
    mc_player_error player;
    mc_math_class_error math;
    const mc_client_image_download_error *image_download;
    const mc_client_image_buffer_error *image_buffer;
    const mc_client_tile_renderer_error *tile_renderer;
    const struct mc_entity_render_distance_error *render_distance;
    const struct mc_client_culling_error *entity_culling;
    const mc_client_manager_draw_error *manager_draw;
    const mc_client_tile_renderer_draw_error *tile_draw;
    const struct mc_particle_error *particle;
    const struct mc_effect_renderer_error *effects;
    const struct mc_tile_identity_set_error *tile_identity_set;
    const struct mc_world_mutation_error *auxiliary_world;
};

struct mc_client_render_batch {
    mc_client_render_batch_state state;
};

typedef struct mc_render_global_grid {
    struct mc_render_global_grid *next;
    mc_client_render_arena arena;
    /* A rebuild's uninterrupted interval in N.chunk_owners, newest first. */
    mc_client_source_dk *newest, *oldest;
    mc_client_source_dk **spatial, **sorted;
} mc_render_global_grid;

struct mc_client_render_global {
    mc_client_render_global_phase phase;
    size_t holds;
    bool active, scene_guard;
    mc_client_render_engine_classes *classes;
    mc_client_render_arena arena;
    mc_client_render_global_fields fields;
    mc_client_render_batch **pending_T;
    mc_client_render_batch *pending_batch;
    unsigned int constructed_batches, published_batches;
    mc_client_display *display; /* Borrowed through retained class/query context leases. */
    mc_client_display_query_names *queries;
    mc_client_tessellator *tessellator; /* Borrowed actual singleton. */
    mc_java_random *star_random;
    unsigned int last_store_pc, last_constructor_pc, star_pc;
    unsigned int star_attempts, accepted_stars, star_vertices, top_quads, bottom_quads;
    int32_t open_list;
    bool matrix_pushed, source_returned, queries_issued;
    mc_client_render_global_error failure, retirement;
    mc_render_global_access *access; /* Native stable interface for this SAME n. */
    mc_client_render_global_world_call *world_call;
    struct mc_client_render_global_sky_call *sky_call;
    struct mc_client_render_global_clouds_call *clouds_call;
    struct mc_client_culling_call *cull_call;
    struct mc_client_render_global_update_call *update_call;
    struct mc_client_render_global_submit_call *submit_call;
    struct mc_client_render_global_entities_call *entities_call;
    mc_client_tile_renderer_consumer tile_consumer;
    mc_client_manager_consumer entity_manager_consumer;
    mc_client_tile_renderer_error tile_consumer_cleanup;
    mc_client_manager_error entity_manager_cleanup;
    mc_world_runtime *world_occurrence;         /* Independent occurrence backing actual k. */
    mc_world_runtime *manager_world_occurrence; /* Independent World hold for legacy TH cleanup. */
    mc_client_render_manager *world_manager;
    mc_render_global_cv *cv_owners;
    mc_client_source_dk *chunk_owners;
    mc_render_global_grid *grids, *latest_grid, *building_grid;
    mc_client_render_list *tile_list_origin; /* Actual constructor-created N.a List. */
    mc_render_global_tile_occurrence *tile_occurrences;
    size_t o_length, n_length, t_length;
    bool world_retiring;
    bool terminal_preserve_manager_world; /* Latched across every terminal retry. */
};

mc_client_render_global_status
mc_render_global_source_fail(mc_client_render_global_error *, mc_client_render_global_status,
                             const char *operation, const char *class_name, const char *method,
                             const char *descriptor, unsigned int pc, bool native_policy);
/* Successful WorldAccess marks may initialize only status and source_returned.
 * Failures retain a complete record. No child calls need retirement. */
void mc_render_global_mark_access(mc_client_render_global *, int32_t, int32_t, int32_t, int32_t,
                                  int32_t, int32_t, bool range, mc_client_render_global_error *);
mc_client_render_global_status mc_render_global_mark_cell(mc_client_render_global *, int32_t,
                                                          int32_t, int32_t,
                                                          mc_client_render_global_error *);
mc_client_render_global_status mc_render_global_mark_range(mc_client_render_global *, int32_t,
                                                           int32_t, int32_t, int32_t, int32_t,
                                                           int32_t,
                                                           mc_client_render_global_error *);

mc_client_render_global_status mc_render_global_fail(mc_client_render_global_error *,
                                                     mc_client_render_global_status, const char *,
                                                     const char *, unsigned int,
                                                     bool native_policy);
bool mc_render_global_graphics(mc_client_render_global *, unsigned int enclosing_pc);
bool mc_render_global_display(mc_client_render_global *, unsigned int source_pc);
bool mc_render_global_fp(mc_client_render_global *, const char *method, unsigned int pc);
void mc_render_global_grids_free(mc_client_render_global *);
/* Caller has ended source admission and proved actual N quiescence. May run
 * inside its native cleanup guard; never used for an ordinary World change. */
mc_client_render_global_status
mc_render_global_entities_end_consumers(mc_client_render_global *, mc_client_render_global_error *);
/* Native-only end of old DK private bounds after this SAME successful actual
 * N.a(World) replacement. Source DK.c already cleared its World. Keep bounded
 * arena headers, source call receipts, current DKs/GL lists and N admission.
 * No terminal flag, source close, World detach or dispatcher mutation. */
mc_client_render_global_status
mc_render_global_world_collect_displaced(mc_client_render_global_world_call *,
                                         mc_client_render_global_error *);
bool mc_render_global_stars(mc_client_render_global *);
bool mc_render_global_sky(mc_client_render_global *);
/* Native proof for the actual N List.get551 result. The caller owns entered N
 * and a NULL output slot. No arbitrary source pointer is interpreted as a Tile;
 * success supplies one independent nullable Tile occurrence to the caller. */
mc_client_render_global_status
mc_render_global_tile_list_get(mc_client_render_global *, mc_client_render_list *, int32_t index,
                               mc_tile_entity **owned_tile, mc_client_render_global_error *);
/* End only this N's native shared-list occurrences. Caller has completed source
 * clear249, or has admitted terminal native cleanup; no source field is changed. */
void mc_render_global_tile_list_release(mc_client_render_global *);
/* Native-only capture of the existing CV occurrence's actual backing World.
 * Source fields are not read/repaired and no source method runs. The caller
 * already holds/enters this same N, supplies its actual captured CV, and owns
 * a NULL output slot. Success returns one nullable World binding occurrence;
 * release it after the synchronous CV/error workspace is fully retired. */
mc_client_render_global_status mc_render_global_cv_capture_world(mc_client_render_global *,
                                                                 const mc_client_render_blocks *,
                                                                 mc_world_runtime **owned_out,
                                                                 mc_client_render_global_error *);
bool mc_render_batch_construct(mc_client_render_global *, mc_client_render_batch *,
                               unsigned int enclosing_pc);

#endif
