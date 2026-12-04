#ifndef MC_WORLD_RUNTIME_POPULATION_LAKE_SPRING_INTERNAL_H
#define MC_WORLD_RUNTIME_POPULATION_LAKE_SPRING_INTERNAL_H

#include "mc/world/runtime/population/lake_spring.h"

/* Population uses its active child record as exclusive scratch. On failure,
 * the record includes the canonical diagnostics of unreached children. */
mc_world_storage_status mc_population_lake_place_in_place(const mc_population_lake_feature *feature,
                                                          mc_world_runtime *world,
                                                          mc_java_random *random, int32_t x,
                                                          int32_t y, int32_t z, bool *out,
                                                          mc_population_lake_spring_error *error);
mc_world_storage_status mc_population_spring_place_in_place(
    const mc_population_spring_feature *feature, mc_world_runtime *world, mc_java_random *random,
    int32_t x, int32_t y, int32_t z, bool *out, mc_population_lake_spring_error *error);

#endif
