#ifndef MC_WORLD_RUNTIME_DOOR_NEIGHBOR_INTERNAL_H
#define MC_WORLD_RUNTIME_DOOR_NEIGHBOR_INTERNAL_H

#include "../world_execution_internal.h"

bool mc_world_mutation_door_neighbor(mc_world_runtime *, const mc_block *, int32_t, int32_t,
                                     int32_t, int32_t, mc_world_mutation_error *,
                                     mc_world_mutation_execution_call *,
                                     mc_world_runtime_classes *);

#endif
