#include "../../../../block/registry/registry_internal.h"
#include "../../../../block/registry/runtime_internal.h"
#include "../../block_queries_internal.h"
#include "../../collision/blocks_internal.h"
#include "../../power/power_internal.h"
#include "../../solid_support_execution_internal.h"
#include "../mutation_internal.h"
#include "../piston_internal.h"
#include "mc/core/java/java.h"
#include "mc/world/runtime/auxiliary.h"
#include "neighbor_internal.h"

#include <stdlib.h>
#include <string.h>

typedef union door_scratch {
    mc_world_collision_error value;
    mc_world_solid_support_detail support;
    mc_world_mutation_error mutation;
    mc_world_power_error power;
    mc_world_auxiliary_error effect;
} door_scratch;

typedef struct door_frame {
    mc_world_runtime *world;
    const mc_block *block;
    mc_world_mutation_error *error;
    mc_world_mutation_execution_call *owned;
    mc_world_runtime_classes *code;
    door_scratch *scratch;
    const char *method;
} door_frame;

static mc_entity_tick_execution_site reached(door_frame *f, int pc) {
    f->error->hook_class = "le";
    f->error->hook_method = f->method;
    f->error->hook_bytecode = (unsigned int)pc;
    return (mc_entity_tick_execution_site){"le", f->method[0] == 'b' ? "b" : "a", f->method + 1,
                                           pc};
}

static bool workspace(door_frame *f) {
    if (f->scratch == NULL)
        f->scratch = malloc(sizeof(*f->scratch));
    return f->scratch != NULL ||
           mc_world_mutation_fail(f->world, f->error, MC_WORLD_STORAGE_ALLOCATION_FAILED,
                                  "Door reached child diagnostics");
}

static bool failed(door_frame *f, mc_world_storage_error cause) {
    f->error->status = cause.status;
    f->error->cause = cause;
    f->error->operation = cause.operation;
    if (f->world != NULL)
        f->world->last_error = cause;
    return false;
}

static bool nested(door_frame *f, int pc, const mc_world_mutation_error *child) {
    if (child != f->error)
        *f->error = *child;
    if (f->error->cause_hook_class == NULL) {
        f->error->cause_hook_class = f->error->hook_class;
        f->error->cause_hook_method = f->error->hook_method;
        f->error->cause_hook_bytecode = f->error->hook_bytecode;
    }
    reached(f, pc);
    return false;
}

static bool value(door_frame *f, int pc, int32_t x, int32_t y, int32_t z, bool metadata,
                  int32_t *out) {
    const mc_entity_tick_execution_site site = reached(f, pc);
    if (f->world == NULL) {
        f->error->door_source_null = true;
        mc_world_mutation_execution_note_door_null(f->owned, site);
        return mc_world_mutation_fail(NULL, f->error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                      "Door null World at block lookup");
    }
    if (f->owned != NULL)
        return mc_world_mutation_execution_get(f->owned, f->world, x, y, z, metadata, out, f->error,
                                               site);
    if (!workspace(f))
        return false;
    mc_world_collision_error *child = &f->scratch->value;
    mc_world_collision_error_init(child);
    if (mc_world_collision_block_value_held(f->world, x, y, z, metadata, out, child) ==
        MC_WORLD_STORAGE_OK)
        return true;
    mc_world_mutation_copy_access(f->error, &child->nearby);
    f->error->registry = child->nearby.query.registry;
    return failed(f, child->nearby.query.cause);
}

static bool support(door_frame *f, int32_t x, int32_t y, int32_t z, bool *out) {
    const mc_entity_tick_execution_site site = reached(f, 118);
    const mc_world_solid_support_detail *detail;
    if (f->owned != NULL) {
        mc_world_storage_status status = MC_WORLD_STORAGE_OK;
        const mc_world_solid_support_execution *child = NULL;
        if (mc_world_mutation_execution_support(f->owned, f->world, x, y, z, out, &status, &child,
                                                site))
            return true;
        f->error->status = status;
        if (child == NULL || child->native_stopped || status == MC_WORLD_STORAGE_OK)
            return false;
        detail = &child->detail;
    } else {
        if (!workspace(f))
            return false;
        detail = &f->scratch->support;
        if (mc_world_solid_support_detailed_held(f->world, x, y, z, out, &f->scratch->support) ==
            MC_WORLD_STORAGE_OK)
            return true;
    }
    mc_world_mutation_copy_access(f->error, &detail->access);
    f->error->registry = detail->error.registry;
    f->error->support_bytecode = detail->error.bytecode;
    return failed(f, detail->error.cause);
}

static bool remove_block(door_frame *f, int pc, int32_t x, int32_t y, int32_t z) {
    const mc_entity_tick_execution_site site = reached(f, pc);
    if (f->owned != NULL)
        return mc_world_mutation_execution_remove(f->owned, f->world, x, y, z, f->error, site) ||
               nested(f, pc, f->error);
    if (!workspace(f))
        return false;
    bool changed;
    mc_world_mutation_error *child = &f->scratch->mutation;
    mc_world_mutation_error_init(child);
    return mc_world_runtime_piston_set(f->code, f->world, x, y, z, 0, false, 0, true, &changed,
                                       child) == MC_WORLD_STORAGE_OK ||
           nested(f, pc, child);
}

static bool power_error(door_frame *f, const mc_world_power_error *child) {
    f->error->power = *child;
    mc_world_mutation_copy_access(f->error, &child->access);
    f->error->registry = child->registry;
    return failed(f, child->cause);
}

/* FD.s and FD.a(Player,IIIII) still have legacy-only descendant graphs.
 * Preserve the already completed LE prefix, and refuse only this reached
 * retained invocation before an unowned getter or observer can run. */
static bool retained_boundary(door_frame *f, mc_entity_tick_execution_site site,
                              const char *operation) {
    if (!mc_world_mutation_execution_current(f->owned, f->world, site))
        return false;
    mc_world_runtime_execution_result_note(mc_world_mutation_execution_result_of(f->owned),
                                           MC_WORLD_STORAGE_UNSUPPORTED_STATE, operation, site);
    return false;
}

static bool indirect_power(door_frame *f, int pc, int32_t x, int32_t y, int32_t z, bool *out) {
    const mc_entity_tick_execution_site site = reached(f, pc);
    if (f->owned != NULL)
        return retained_boundary(f, site, "Door indirect power requires retained descendants");
    if (!workspace(f))
        return false;
    mc_world_power_error *child = &f->scratch->power;
    return mc_world_power_neighbors_held(f->world, x, y, z, out, child) == MC_WORLD_STORAGE_OK ||
           power_error(f, child);
}

static bool provides_power(door_frame *f, int pc, int32_t id, bool *out) {
    *out = false;
    if (id <= 0)
        return true;
    const mc_entity_tick_execution_site site = reached(f, pc - 6);
    if (f->owned != NULL && !mc_world_mutation_execution_current(f->owned, f->world, site))
        return false;
    mc_registry_block_m_view table = {0};
    mc_registry_error registry = mc_world_mutation_empty_registry();
    const mc_block *source = NULL;
    if (mc_registry_block_m_get(f->block->classes, &table, &registry) != MC_REGISTRY_OK)
        return mc_world_mutation_registry_fail_in(f->world, f->block->classes, f->error, &registry,
                                                  "Door neighbor Block array");
    reached(f, pc - 1);
    if (mc_registry_block_m_at(&table, id, &source, &registry) != MC_REGISTRY_OK)
        return mc_world_mutation_registry_fail_in(f->world, f->block->classes, f->error, &registry,
                                                  "Door neighbor Block index");
    const mc_entity_tick_execution_site invocation = reached(f, pc);
    if (!workspace(f))
        return false;
    mc_world_power_error *child = &f->scratch->power;
    if (mc_world_block_power_capability_held(source, out, child) == MC_WORLD_STORAGE_OK)
        return true;
    f->error->door_source_null = source == NULL;
    if (source == NULL)
        mc_world_mutation_execution_note_door_null(f->owned, invocation);
    return power_error(f, child);
}

static bool write_metadata(door_frame *f, int pc, int32_t x, int32_t y, int32_t z,
                           int32_t metadata) {
    const mc_entity_tick_execution_site site = reached(f, pc);
    if (f->owned != NULL)
        return mc_world_mutation_execution_metadata(f->owned, f->world, x, y, z, metadata, f->error,
                                                    site) ||
               nested(f, pc, f->error);
    if (!workspace(f))
        return false;
    mc_world_mutation_error *child = &f->scratch->mutation;
    mc_world_mutation_error_init(child);
    return mc_world_runtime_piston_metadata(f->code, f->world, x, y, z, metadata, child) ==
               MC_WORLD_STORAGE_OK ||
           nested(f, pc, child);
}

static bool powered_state(door_frame *f, int32_t x, int32_t y, int32_t z, bool powered) {
    int32_t metadata, id;
    if (!value(f, 5, x, y, z, true, &metadata))
        return false;
    const int32_t below = mc_java_i32_sub(y, 1), above = mc_java_i32_add(y, 1);
    if (metadata & 8) {
        if (!value(f, 25, x, below, z, false, &id))
            return false;
        return id != f->block->fields.bn || powered_state(f, x, below, z, powered) ||
               nested(f, 45, f->error);
    }
    int32_t live;
    if (!value(f, 54, x, y, z, true, &live))
        return false;
    if (((live & 4) != 0) == powered)
        return true;
    if (!value(f, 87, x, above, z, false, &id))
        return false;
    if (id == f->block->fields.bn && !write_metadata(f, 108, x, above, z, (metadata ^ 4) + 8))
        return false;
    if (!write_metadata(f, 120, x, y, z, metadata ^ 4))
        return false;
    const mc_entity_tick_execution_site site = reached(f, 134);
    if (f->owned != NULL) {
        if (!mc_world_mutation_execution_observe_range(f->owned, f->world, x, below, z, x, y, z,
                                                       f->error, site))
            return nested(f, 134, f->error);
    } else {
        if (!workspace(f))
            return false;
        mc_world_mutation_error *child = &f->scratch->mutation;
        mc_world_mutation_error_init(child);
        if (!mc_world_mutation_observe_range(f->world, x, below, z, x, y, z, child))
            return nested(f, 134, child);
    }
    const mc_entity_tick_execution_site effect_site = reached(f, 147);
    if (f->owned != NULL)
        return retained_boundary(f, effect_site,
                                 "Door auxiliary effect requires retained observer transport");
    if (!workspace(f))
        return false;
    mc_world_auxiliary_error *effect = &f->scratch->effect;
    *effect = (mc_world_auxiliary_error){0};
    if (mc_world_runtime_auxiliary_effect(f->world, NULL, 1003, x, y, z, 0, effect) ==
        MC_WORLD_STORAGE_OK)
        return true;
    f->error->world_access_bytecode = effect->world_access_pc;
    f->error->world_access_failure = effect->world_access_failure;
    f->error->door_source_null =
        effect->source_exception && effect->exception_class != NULL &&
        strcmp(effect->exception_class, "java/lang/NullPointerException") == 0;
    return failed(f, effect->cause);
}

static bool neighbor(door_frame *f, int32_t x, int32_t y, int32_t z, int32_t source_id) {
    int32_t metadata, id;
    bool capable;
    if (!value(f, 5, x, y, z, true, &metadata))
        return false;
    const int32_t below = mc_java_i32_sub(y, 1), above = mc_java_i32_add(y, 1);
    if (metadata & 8) {
        if (!value(f, 25, x, below, z, false, &id))
            return false;
        if (id != f->block->fields.bn && !remove_block(f, 41, x, y, z))
            return false;
        if (!provides_power(f, 56, source_id, &capable))
            return false;
        return !capable || neighbor(f, x, below, z, source_id) || nested(f, 72, f->error);
    }
    if (!value(f, 88, x, above, z, false, &id))
        return false;
    bool removed = id != f->block->fields.bn;
    if (removed && !remove_block(f, 105, x, y, z))
        return false;
    bool solid;
    if (!support(f, x, below, z, &solid))
        return false;
    if (!solid) {
        if (!remove_block(f, 132, x, y, z) || !value(f, 144, x, above, z, false, &id))
            return false;
        removed = true;
        if (id == f->block->fields.bn && !remove_block(f, 162, x, above, z))
            return false;
    }
    if (removed) {
        if (f->world->fields.B)
            return true;
        const mc_entity_tick_execution_site site = reached(f, 186);
        if (f->owned != NULL)
            return mc_world_mutation_execution_drop(f->owned, f->world, f->block, x, y, z, metadata,
                                                    f->error, site);
        return mc_world_mutation_drop(f->world, f->block, x, y, z, metadata, f->error) ||
               nested(f, 186, f->error);
    }
    if (!provides_power(f, 203, source_id, &capable))
        return false;
    if (!capable)
        return true;
    bool powered;
    if (!indirect_power(f, 214, x, y, z, &powered))
        return false;
    if (!powered) {
        if (!indirect_power(f, 227, x, above, z, &powered))
            return false;
    }
    f->method = "a(Lfd;IIIZ)V";
    const bool ok = powered_state(f, x, y, z, powered);
    f->method = "b(Lfd;IIII)V";
    return ok || nested(f, 248, f->error);
}

bool mc_world_mutation_door_neighbor(mc_world_runtime *world, const mc_block *block, int32_t x,
                                     int32_t y, int32_t z, int32_t source_id,
                                     mc_world_mutation_error *error,
                                     mc_world_mutation_execution_call *owned,
                                     mc_world_runtime_classes *code) {
    door_frame frame = {world, block, error, owned, code, NULL, "b(Lfd;IIII)V"};
    const bool ok = neighbor(&frame, x, y, z, source_id);
    free(frame.scratch);
    if (ok) {
        error->hook_class = error->hook_method = NULL;
        error->hook_bytecode = 0;
    }
    return ok;
}
