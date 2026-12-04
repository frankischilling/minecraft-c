#ifndef MC_WORLD_RUNTIME_POPULATION_ORE_CLAY_INTERNAL_H
#define MC_WORLD_RUNTIME_POPULATION_ORE_CLAY_INTERNAL_H

#include "mc/world/runtime/population/ore_clay.h"

/* Population may use its active child slot as scratch through the call.
 * Read the diagnostic only when the returned status reports failure. */
mc_world_storage_status mc_population_ore_place_in_place(const mc_population_ore_feature *,
                                                         mc_world_runtime *, mc_java_random *,
                                                         int32_t x, int32_t y, int32_t z, bool *,
                                                         mc_population_ore_clay_error *);
mc_world_storage_status mc_population_clay_feature_init_in_place(mc_population_clay_feature *,
                                                                 mc_world_runtime *, int32_t size,
                                                                 mc_population_ore_clay_error *);
mc_world_storage_status mc_population_clay_place_in_place(const mc_population_clay_feature *,
                                                          mc_world_runtime *, mc_java_random *,
                                                          int32_t x, int32_t y, int32_t z, bool *,
                                                          mc_population_ore_clay_error *);

#endif
