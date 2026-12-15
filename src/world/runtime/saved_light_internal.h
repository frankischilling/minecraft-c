#ifndef MC_WORLD_RUNTIME_SAVED_LIGHT_INTERNAL_H
#define MC_WORLD_RUNTIME_SAVED_LIGHT_INTERNAL_H

#include "mc/world/chunk/object.h"
#include "mc/world/runtime/queries.h"

typedef struct mc_saved_light_view {
    const mc_chunk_state *chunk;
    const mc_world_chunk_nibble *plane;
    const mc_world_chunk *object;
} mc_saved_light_view;

/* Same Source body and admission as the public saved-light query. error must
 * be non-NULL and already contain the canonical successful query receipt.
 * Success leaves it canonical without copying the whole diagnostic. Failure
 * retains the complete reached receipt; the caller must abort, not reuse it.
 * Propagation initializes its own query child once and exits on first failure;
 * synchronous reentrant operations own independent frames.
 */
mc_world_storage_status mc_world_runtime_saved_light_canonical(mc_world_runtime *world,
                                                               const mc_world_light_type *type,
                                                               int32_t x, int32_t y, int32_t z,
                                                               int32_t *out,
                                                               mc_world_query_error *error);

/* A callback-free resident hit can return the resolved Chunk and the plane
 * read for this sample. Initialize the view to zero. The caller holds its
 * World call and uses the view before another provider operation or callback. */
mc_world_storage_status
mc_world_runtime_saved_light_with_view(mc_world_runtime *world, const mc_world_light_type *type,
                                       int32_t x, int32_t y, int32_t z, int32_t *out,
                                       mc_world_query_error *error, mc_saved_light_view *view);

#endif
