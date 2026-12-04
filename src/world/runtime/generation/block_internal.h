#ifndef MC_WORLD_RUNTIME_GENERATION_BLOCK_INTERNAL_H
#define MC_WORLD_RUNTIME_GENERATION_BLOCK_INTERNAL_H

#include "generation_internal.h"

#include "../../../block/registry/registry_internal.h"
#include "../construction_internal.h"
#include "../runtime_internal.h"

static inline const mc_registry_classes *
mc_world_generation_ready_registry(const mc_chunk_provider *provider) {
    const mc_world_runtime *world = provider->world;
    const mc_registry_classes *registry =
        world == NULL || world->classes == NULL ? NULL : world->classes->registry;
    if (registry == NULL || registry->entered != 0 || registry->blocks_phase != MC_REGISTRY_READY)
        return NULL;
    return registry;
}

bool mc_world_generation_block_slow(mc_chunk_provider *provider,
                                    mc_world_generation_block_slot slot, unsigned int static_pc,
                                    unsigned int field_pc, unsigned int *inner_pc, int32_t *out,
                                    mc_world_generation_error *error);

/* A ready Block field read neither initializes a class nor calls into the World.
 * Resolve the selected slot on every read. The ordinary path handles missing
 * bindings, class initialization and null receivers at their reached sites. */
static inline bool mc_world_generation_block(mc_chunk_provider *provider,
                                             mc_world_generation_block_slot slot,
                                             unsigned int static_pc, unsigned int field_pc,
                                             unsigned int *inner_pc, int32_t *out,
                                             mc_world_generation_error *error) {
    const mc_registry_classes *registry = mc_world_generation_ready_registry(provider);
    if (registry != NULL) {
        const mc_block *block = registry->blocks.named[slot];
        if (block != NULL) {
            *inner_pc = field_pc;
            *out = block->fields.bn;
            return true;
        }
    }
    return mc_world_generation_block_slow(provider, slot, static_pc, field_pc, inner_pc, out,
                                          error);
}

#endif
