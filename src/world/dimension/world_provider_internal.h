#ifndef MC_WORLD_PROVIDER_INTERNAL_H
#define MC_WORLD_PROVIDER_INTERNAL_H

#include "mc/world/dimension/world_chunk_manager.h"

/* Actual private xa.h storage, never an independent color array. */
float *mc_world_provider_sunrise_storage(mc_world_provider *);

/* Retain the provider and capture its current brightness table, which may be
 * null. The caller releases the provider after its last use of the table. */
mc_world_provider_status mc_world_provider_retain_light_table(mc_world_provider *, const float **);

/* The actual virtual light-table operation, also called by final bind after
 * biome setup. Requires a READY owner with its constructor-created f storage
 * and the strict FP environment. Fills that same array in source index order;
 * no World, biome, flags, source PCs or clock are read or changed. A standalone
 * call does not stand in for successful bind/setup. Admission failure preserves
 * the array and all other owner fields. */
mc_world_provider_status mc_world_provider_initialize_light_table(mc_world_provider *dimension,
                                                                  mc_world_provider_error *error);

struct mc_biome_point_replay;

/* Same lookup with an optional per-spawning-call replay slot. The World keeps
 * its Registry alive for the slot lifetime. A Manager attached to another
 * Registry uses the ordinary path. */
mc_world_provider_status
mc_world_chunk_manager_spawn_chunk(mc_world_chunk_manager *, int32_t chunk_x, int32_t chunk_z,
                                   const mc_biome **, mc_world_chunk_manager_error *,
                                   const mc_registry_classes *, struct mc_biome_point_replay *);

#endif
