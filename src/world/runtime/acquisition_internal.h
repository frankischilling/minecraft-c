#ifndef MC_WORLD_RUNTIME_ACQUISITION_INTERNAL_H
#define MC_WORLD_RUNTIME_ACQUISITION_INTERNAL_H

#include "mc/world/runtime/acquisition_error.h"

/* Actual client OK.c on an explicitly captured provider. Its actual World
 * owner remains held by the enclosing caller. Pending removal occurs even on
 * hits; generation/population use that same provider receiver. No source-v
 * substitution or mutable cache export is performed. */
mc_chunk_acquire_status
mc_world_runtime_acquire_captured_provider(mc_chunk_provider *, int32_t, int32_t, mc_chunk_state **,
                                           mc_world_runtime_acquisition_error *);

mc_chunk_acquire_status mc_world_runtime_get_detailed(mc_world_runtime *runtime, int32_t x,
                                                      int32_t z, mc_chunk_state **out,
                                                      mc_world_runtime_acquisition_error *error);

/* The same single GET, admission and failure receipt. A successful call leaves
 * error untouched; callers may inspect it only after a non-OK result. This
 * keeps descendant diagnostic construction off scalar-query cache hits. */
mc_chunk_acquire_status mc_world_runtime_get_failure(mc_world_runtime *runtime, int32_t x,
                                                     int32_t z, mc_chunk_state **out,
                                                     mc_world_runtime_acquisition_error *error);

/* Same GET for ordinary scalar callers that only project the storage cause.
 * Writes cause on failure and leaves it untouched on success. */
mc_chunk_acquire_status mc_world_runtime_get_failure_cause(mc_world_runtime *runtime, int32_t x,
                                                           int32_t z, mc_chunk_state **out,
                                                           mc_world_storage_error *cause);

typedef struct mc_world_acquisition_failure_projection {
    void (*write)(mc_world_runtime *, const mc_world_runtime_acquisition_error *, void *);
    void *out;
} mc_world_acquisition_failure_projection;

/* Perform one ordinary GET. On failure, project the filled acquisition
 * receipt while it is live. The writer performs only diagnostic writes. */
mc_chunk_acquire_status
mc_world_runtime_get_projected_failure(mc_world_runtime *, int32_t x, int32_t z, mc_chunk_state **,
                                       const mc_world_acquisition_failure_projection *);

typedef struct mc_world_query_acquisition_failure {
    mc_world_storage_error cause;
    mc_registry_error registry;
    mc_world_population_context population;
    const mc_world_source_chunk_error *source_chunk;
} mc_world_query_acquisition_failure;

static inline mc_world_query_acquisition_failure
mc_world_query_acquisition_failure_of(const mc_world_runtime_acquisition_error *detail) {
    return (mc_world_query_acquisition_failure){.cause = detail->cause,
                                                .registry = detail->registry,
                                                .population = detail->population,
                                                .source_chunk = detail->source_chunk};
}

/* Project a failed GET for World queries without reserving the full receipt
 * in the caller. Successful GETs leave the projection untouched. */
mc_chunk_acquire_status mc_world_runtime_get_query_failure(mc_world_runtime *, int32_t x, int32_t z,
                                                           mc_chunk_state **,
                                                           mc_world_query_acquisition_failure *);

/* The ordinary block body, with the same failure-only diagnostic convention.
 * Every failed result supplies the complete acquisition/unreached baseline,
 * including failures before or after the actual provider invocation. */
mc_world_storage_status
mc_world_runtime_block_get_failure(mc_world_runtime *runtime, int32_t x, int32_t y, int32_t z,
                                   int32_t *out, mc_world_storage_error *error,
                                   mc_world_runtime_acquisition_error *acquisition);

/* The same convention and one-provider-call contract for World.e(III)I. */
mc_world_storage_status
mc_world_runtime_metadata_get_failure(mc_world_runtime *runtime, int32_t x, int32_t y, int32_t z,
                                      int32_t *out, mc_world_storage_error *error,
                                      mc_world_runtime_acquisition_error *acquisition);

typedef struct mc_world_metadata_source_error {
    bool source_exception;
    const char *exception_class;
    unsigned int world_pc, chunk_pc, nibble_pc;
} mc_world_metadata_source_error;

/* Same metadata body and failure-only acquisition contract, with the actual
 * FD68/LM7/WI array-load failure sites kept separately from native policy. */
mc_world_storage_status mc_world_runtime_metadata_get_source_failure(
    mc_world_runtime *, int32_t x, int32_t y, int32_t z, int32_t *out, mc_world_storage_error *,
    mc_world_runtime_acquisition_error *, mc_world_metadata_source_error *);

/* SAME quiet setter with the actual FD70/LM14/WI first backing-read failure.
 * A reached normal Chunk dirty store remains applied on source failure. */
mc_world_storage_status mc_world_runtime_metadata_set_quiet_source_failure(
    mc_world_runtime *, int32_t x, int32_t y, int32_t z, int32_t metadata, bool *out,
    mc_world_storage_error *, mc_world_runtime_acquisition_error *,
    mc_world_metadata_source_error *);

#endif
