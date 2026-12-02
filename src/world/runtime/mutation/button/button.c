#include "../mutation_internal.h"
#include "../piston_internal.h"
#include "button_internal.h"

#include "../../../../block/registry/registry_internal.h"
#include "../../../../block/registry/runtime_internal.h"
#include "../../block_queries_internal.h"
#include "../../collision/blocks_internal.h"
#include "../../solid_support_execution_internal.h"
#include "mc/core/java/java.h"

#include <stdlib.h>

typedef union button_scratch {
    mc_world_collision_error value;
    mc_world_solid_support_detail support;
    mc_world_mutation_error mutation;
} button_scratch;

typedef struct button_frame {
    mc_world_runtime *world;
    const mc_block *block;
    mc_world_mutation_error *error;
    mc_world_mutation_execution_call *owned;
    mc_world_runtime_classes *code;
    button_scratch *scratch;
    const char *method;
    const char *descriptor;
} button_frame;

static mc_entity_tick_execution_site button_site(const button_frame *f, unsigned int pc) {
    return (mc_entity_tick_execution_site){"oi", f->method, f->descriptor + 1, (int)pc};
}

static void button_at(const button_frame *f, unsigned int pc) {
    f->error->hook_class = "oi";
    f->error->hook_method = f->descriptor;
    f->error->hook_bytecode = pc;
}

static bool button_done(button_frame *f) {
    f->error->hook_class = f->error->hook_method = NULL;
    f->error->hook_bytecode = 0;
    return true;
}

static bool button_workspace(button_frame *f, unsigned int pc) {
    button_at(f, pc);
    if (f->world == NULL)
        return mc_world_mutation_fail(NULL, f->error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                      "Button actual null World receiver");
    if (f->scratch == NULL)
        f->scratch = malloc(sizeof(*f->scratch));
    return f->scratch != NULL ||
           mc_world_mutation_fail(f->world, f->error, MC_WORLD_STORAGE_ALLOCATION_FAILED,
                                  "Button reached child diagnostic allocation");
}

static bool button_storage(button_frame *f, mc_world_storage_error cause) {
    f->error->status = cause.status;
    f->error->operation = cause.operation;
    f->error->cause = cause;
    if (f->world != NULL)
        f->world->last_error = cause;
    return false;
}

static void button_access(button_frame *f, const mc_world_nearby_error *child) {
    f->error->nearby = *child;
    f->error->query = child->query;
    f->error->population = child->query.population;
    f->error->entity = child->entity;
    f->error->tile_entity = child->tile_entity;
    f->error->batch = child->batch;
    f->error->load_entity = child->load_entity;
    f->error->activation_bytecode = child->activation_bytecode;
    f->error->activation_world_bytecode = child->activation_world_bytecode;
    f->error->load_bytecode = child->load_bytecode;
    f->error->load_builder_bytecode = child->load_builder_bytecode;
}

static bool button_nested(button_frame *f, unsigned int pc, const mc_world_mutation_error *child) {
    if (f->error != child)
        *f->error = *child;
    if (f->error->cause_hook_class == NULL) {
        f->error->cause_hook_class = f->error->hook_class;
        f->error->cause_hook_method = f->error->hook_method;
        f->error->cause_hook_bytecode = f->error->hook_bytecode;
    }
    button_at(f, pc);
    if (f->world != NULL && f->error->cause.status != MC_WORLD_STORAGE_OK)
        f->world->last_error = f->error->cause;
    return false;
}

static bool button_metadata(button_frame *f, unsigned int pc, int32_t x, int32_t y, int32_t z,
                            int32_t *out) {
    button_at(f, pc);
    if (f->owned != NULL)
        return mc_world_mutation_execution_get(f->owned, f->world, x, y, z, true, out, f->error,
                                               button_site(f, pc));
    if (!button_workspace(f, pc))
        return false;
    mc_world_collision_error *child = &f->scratch->value;
    mc_world_collision_error_init(child);
    if (mc_world_collision_block_value_held(f->world, x, y, z, true, out, child) ==
        MC_WORLD_STORAGE_OK)
        return true;
    button_access(f, &child->nearby);
    f->error->registry = child->nearby.query.registry;
    return button_storage(f, child->nearby.query.cause);
}

static bool button_support(button_frame *f, unsigned int pc, int32_t x, int32_t y, int32_t z,
                           bool *out) {
    button_at(f, pc);
    if (f->owned != NULL) {
        mc_world_storage_status status = MC_WORLD_STORAGE_OK;
        const mc_world_solid_support_execution *child = NULL;
        if (mc_world_mutation_execution_support(f->owned, f->world, x, y, z, out, &status, &child,
                                                button_site(f, pc)))
            return true;
        f->error->status = status;
        if (child != NULL && !child->native_stopped && status != MC_WORLD_STORAGE_OK) {
            button_access(f, &child->detail.access);
            f->error->registry = child->detail.error.registry;
            f->error->support_bytecode = child->detail.error.bytecode;
            return button_storage(f, child->detail.error.cause);
        }
        return false;
    }
    if (!button_workspace(f, pc))
        return false;
    mc_world_solid_support_detail *child = &f->scratch->support;
    if (mc_world_solid_support_detailed_held(f->world, x, y, z, out, child) == MC_WORLD_STORAGE_OK)
        return true;
    button_access(f, &child->access);
    f->error->registry = child->error.registry;
    f->error->support_bytecode = child->error.bytecode;
    return button_storage(f, child->error.cause);
}

static bool button_drop_remove(button_frame *f, unsigned int metadata_pc, unsigned int drop_pc,
                               unsigned int remove_pc, int32_t x, int32_t y, int32_t z) {
    int32_t metadata;
    if (!button_metadata(f, metadata_pc, x, y, z, &metadata))
        return false;
    button_at(f, drop_pc);
    if (f->owned != NULL) {
        if (!mc_world_mutation_execution_drop(f->owned, f->world, f->block, x, y, z, metadata,
                                              f->error, button_site(f, drop_pc)))
            return false;
        button_at(f, remove_pc);
        if (!mc_world_mutation_execution_remove(f->owned, f->world, x, y, z, f->error,
                                                button_site(f, remove_pc))) {
            if (f->error->status != MC_WORLD_STORAGE_OK)
                return button_nested(f, remove_pc, f->error);
            button_at(f, remove_pc);
            return false;
        }
        return true;
    }
    if (!mc_world_mutation_drop(f->world, f->block, x, y, z, metadata, f->error))
        return button_nested(f, drop_pc, f->error);
    if (!button_workspace(f, remove_pc))
        return false;
    mc_world_mutation_error *child = &f->scratch->mutation;
    mc_world_mutation_error_init(child);
    bool ignored;
    if (mc_world_runtime_block_set(f->world, x, y, z, 0, &ignored, child) != MC_WORLD_STORAGE_OK)
        return button_nested(f, remove_pc, child);
    return true;
}

/* The first support predicate short-circuits. The neighbor's later four
 * support calls all execute before the orientation comparisons finish. */
static bool button_neighbor(button_frame *f, int32_t x, int32_t y, int32_t z) {
    const int32_t xs[] = {mc_java_i32_sub(x, 1), mc_java_i32_add(x, 1), x, x};
    const int32_t zs[] = {z, z, mc_java_i32_sub(z, 1), mc_java_i32_add(z, 1)};
    const unsigned int first_pcs[] = {7, 22, 37, 52};
    const unsigned int neighbor_pcs[] = {35, 57, 79, 101};
    f->method = "a";
    f->descriptor = "a(Lfd;III)Z";
    bool supported = false;
    for (size_t i = 0; i < 4; ++i) {
        if (!button_support(f, first_pcs[i], xs[i], y, zs[i], &supported)) {
            f->method = "b";
            f->descriptor = "b(Lfd;IIII)V";
            return button_nested(f, 6, f->error);
        }
        if (supported)
            break;
    }
    f->method = "i";
    f->descriptor = "i(Lfd;III)Z";
    if (!supported) {
        if (!button_drop_remove(f, 23, 26, 35, x, y, z)) {
            f->method = "b";
            f->descriptor = "b(Lfd;IIII)V";
            return button_nested(f, 6, f->error);
        }
        return button_done(f);
    }
    f->method = "b";
    f->descriptor = "b(Lfd;IIII)V";
    int32_t metadata;
    if (!button_metadata(f, 17, x, y, z, &metadata))
        return false;
    const int32_t orientation = metadata & 7;
    bool detached = false;
    for (size_t i = 0; i < 4; ++i) {
        if (!button_support(f, neighbor_pcs[i], xs[i], y, zs[i], &supported))
            return false;
        if (!supported && orientation == (int32_t)i + 1)
            detached = true;
    }
    if (detached && !button_drop_remove(f, 132, 135, 144, x, y, z))
        return false;
    return button_done(f);
}

static bool button_notify(button_frame *f, unsigned int pc, int32_t x, int32_t y, int32_t z) {
    button_at(f, pc);
    if (f->owned != NULL) {
        if (!mc_world_mutation_execution_current(f->owned, f->world, button_site(f, pc)))
            return false;
        if (!mc_world_mutation_neighbors_in_execution(f->owned, f->world, x, y, z,
                                                      f->block->fields.bn, f->error)) {
            if (f->error->status != MC_WORLD_STORAGE_OK)
                return button_nested(f, pc, f->error);
            button_at(f, pc);
            return false;
        }
        return true;
    }
    if (!button_workspace(f, pc))
        return false;
    mc_world_mutation_error *child = &f->scratch->mutation;
    mc_world_mutation_error_init(child);
    if (!mc_world_mutation_neighbors_with_code(f->code, f->world, x, y, z, f->block->fields.bn,
                                               child))
        return button_nested(f, pc, child);
    return true;
}

/* Metadata outside 1..4 takes the original below-cell fallback. This includes
 * malformed orientation zero and five through seven. Each bn read is late. */
static bool button_attached_notify(button_frame *f, int32_t x, int32_t y, int32_t z,
                                   int32_t orientation, unsigned int first_pc) {
    const bool wall = orientation >= 1 && orientation <= 4;
    const int32_t sx = orientation == 1   ? mc_java_i32_sub(x, 1)
                       : orientation == 2 ? mc_java_i32_add(x, 1)
                                          : x;
    const int32_t sz = orientation == 3   ? mc_java_i32_sub(z, 1)
                       : orientation == 4 ? mc_java_i32_add(z, 1)
                                          : z;
    const unsigned int pc =
        wall ? first_pc + 23u * (unsigned int)(orientation - 1) : first_pc + 86u;
    return button_notify(f, pc, sx, wall ? y : mc_java_i32_sub(y, 1), sz);
}

static bool button_removed(button_frame *f, int32_t x, int32_t y, int32_t z) {
    int32_t metadata;
    if (!button_metadata(f, 5, x, y, z, &metadata))
        return false;
    if ((metadata & 8) > 0 &&
        (!button_notify(f, 27, x, y, z) || !button_attached_notify(f, x, y, z, metadata & 7, 54)))
        return false;
    return button_done(f); /* invokespecial149 reaches the empty base body. */
}

bool mc_world_mutation_button_neighbor(mc_world_runtime *world, const mc_block *block, int32_t x,
                                       int32_t y, int32_t z, mc_world_mutation_error *error,
                                       mc_world_mutation_execution_call *owned,
                                       mc_world_runtime_classes *code) {
    button_frame frame = {world, block, error, owned, code, NULL, "b", "b(Lfd;IIII)V"};
    const bool completed = button_neighbor(&frame, x, y, z);
    free(frame.scratch);
    return completed;
}

bool mc_world_mutation_button_removed(mc_world_runtime *world, const mc_block *block, int32_t x,
                                      int32_t y, int32_t z, mc_world_mutation_error *error,
                                      mc_world_mutation_execution_call *owned,
                                      mc_world_runtime_classes *code) {
    button_frame frame = {world, block, error, owned, code, NULL, "b", "b(Lfd;III)V"};
    const bool completed = button_removed(&frame, x, y, z);
    free(frame.scratch);
    return completed;
}

static bool button_release(button_frame *f, int32_t x, int32_t y, int32_t z) {
    button_at(f, 1);
    if (f->world == NULL)
        return mc_world_mutation_fail(NULL, f->error, MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                      "Button tick actual null World B receiver");
    if (f->world->fields.B)
        return button_done(f);
    int32_t metadata;
    if (!button_metadata(f, 13, x, y, z, &metadata))
        return false;
    if ((metadata & 8) == 0)
        return button_done(f);
    if (!button_workspace(f, 37))
        return false;
    mc_world_mutation_error *child = &f->scratch->mutation;
    mc_world_mutation_error_init(child);
    if (mc_world_runtime_metadata_set(f->world, x, y, z, metadata & 7, child) !=
        MC_WORLD_STORAGE_OK)
        return button_nested(f, 37, child);
    if (!button_notify(f, 49, x, y, z) || !button_attached_notify(f, x, y, z, metadata & 7, 76))
        return false;
    const mc_registry_string *name = NULL;
    button_at(f, 185);
    mc_registry_error registry = mc_world_mutation_empty_registry();
    if (mc_registry_runtime_literal_ascii(f->block->classes, "random.click", &name, &registry) !=
        MC_REGISTRY_OK) {
        f->error->registry = registry;
        return mc_world_mutation_registry_fail(f->world, f->error, &registry,
                                               "Button release click String literal");
    }
    button_at(f, 191);
    mc_world_mutation_error_init(child);
    if (!mc_world_mutation_sound(f->world, (double)x + 0.5, (double)y + 0.5, (double)z + 0.5, name,
                                 0.3f, 0.5f, child))
        return button_nested(f, 191, child);
    button_at(f, 203);
    mc_world_mutation_error_init(child);
    if (!mc_world_mutation_observe_range(f->world, x, y, z, x, y, z, child))
        return button_nested(f, 203, child);
    return button_done(f);
}

bool mc_world_mutation_button_tick(mc_world_runtime *world, const mc_block *block, int32_t x,
                                   int32_t y, int32_t z, mc_world_mutation_error *error) {
    button_frame frame = {world,
                          block,
                          error,
                          NULL,
                          world == NULL ? NULL : world->classes,
                          NULL,
                          "a",
                          "a(Lfd;IIILjava/util/Random;)V"};
    const bool completed = button_release(&frame, x, y, z);
    free(frame.scratch);
    return completed;
}
