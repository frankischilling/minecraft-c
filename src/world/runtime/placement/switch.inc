/* Both switches test the four walls in the same order. Only the Lever can also stand on a floor. */
static bool switch_base_predicate(mc_world_placement_error *e, const mc_block *block,
                                  mc_world_runtime *world, int32_t x, int32_t y, int32_t z,
                                  bool *out) {
    const int32_t xs[] = {mc_java_i32_sub(x, 1), mc_java_i32_add(x, 1), x, x, x};
    const int32_t ys[] = {y, y, y, y, mc_java_i32_sub(y, 1)};
    const int32_t zs[] = {z, z, mc_java_i32_sub(z, 1), mc_java_i32_add(z, 1), z};
    const unsigned int calls[] = {7, 22, 37, 52, 67};
    const unsigned int returns[] = {14, 29, 44, 59, 74};
    bool value = false;
    const size_t count = block->kind == MC_BLOCK_BUTTON ? 4 : 5;
    unsigned int returned = count == 4 ? 61u : 76u;
    for (size_t i = 0; i < count; ++i) {
        e->site.pc = e->base.pc = calls[i];
        if (!torch_solid(e, world, xs[i], ys[i], zs[i], &value))
            return false;
        if (value) {
            returned = returns[i];
            break;
        }
    }
    e->site.pc = e->base.pc = returned;
    e->base_returned = e->predicate_returned = true;
    e->base_value = *out = value;
    return true;
}

static bool switch_face_predicate(mc_world_placement_error *e, const mc_block *block,
                                  mc_world_runtime *world, int32_t x, int32_t y, int32_t z,
                                  int32_t face, bool *out) {
    const bool button = block->kind == MC_BLOCK_BUTTON;
    const int32_t first = button ? 2 : 1;
    const unsigned int miss = button ? 85u : 106u;
    e->site = site(button ? "oi" : "xr", "a", "(Lfd;IIII)Z", miss);
    e->predicate_entered = true;
    bool value = false;
    if (face >= first && face <= 5) {
        const int32_t xs[] = {x, x, x, mc_java_i32_add(x, 1), mc_java_i32_sub(x, 1)};
        const int32_t ys[] = {mc_java_i32_sub(y, 1), y, y, y, y};
        const int32_t zs[] = {z, mc_java_i32_add(z, 1), mc_java_i32_sub(z, 1), z, z};
        const size_t i = (size_t)(face - 1);
        e->site.pc = 13u + 21u * (unsigned int)(face - first);
        if (!torch_solid(e, world, xs[i], ys[i], zs[i], &value))
            return false;
        if (value)
            e->site.pc = 20u + 21u * (unsigned int)(face - first);
        else
            e->site.pc = miss;
    }
    e->predicate_returned = true;
    *out = value;
    return true;
}

typedef enum block_mutation_child {
    BLOCK_MUTATION_METADATA,
    BLOCK_MUTATION_RANGE,
    BLOCK_MUTATION_SOUND,
    BLOCK_MUTATION_NEIGHBORS,
    BLOCK_MUTATION_DROP,
    BLOCK_MUTATION_REMOVE
} block_mutation_child;

/* One successful child has no failed producer to retain. A failed child stays
 * intact, including all receipts, until the enclosing placement is retired. */
static bool block_mutation_call(mc_world_placement_error *e, const mc_block *block,
                                mc_world_runtime *world, int32_t x, int32_t y, int32_t z,
                                int32_t argument, block_mutation_child child) {
    if (!hold_world(e, world))
        return false;
    if (e->work->mutation == NULL) {
        e->work->mutation = malloc(sizeof(*e->work->mutation));
        if (e->work->mutation == NULL) {
            fail(e, MC_WORLD_STORAGE_ALLOCATION_FAILED,
                 "Block interaction retained mutation diagnostic", true);
            return false;
        }
        e->mutation = e->work->mutation;
    }
    mc_world_mutation_error *lower = e->work->mutation;
    mc_world_mutation_error_init(lower);
    mc_world_storage_error admission = {0};
    mc_world_storage_status status = mc_world_runtime_call_enter(world, &admission);
    if (status != MC_WORLD_STORAGE_OK) {
        fail(e, status, admission.operation, true);
        e->cause = admission;
        return false;
    }
    bool completed = false, ignored;
    switch (child) {
        case BLOCK_MUTATION_METADATA:
            completed = mc_world_runtime_piston_metadata(e->work->block_code_classes, world, x, y,
                                                         z, argument, lower) == MC_WORLD_STORAGE_OK;
            break;
        case BLOCK_MUTATION_RANGE:
            completed = mc_world_mutation_observe_range(world, x, mc_java_i32_sub(y, argument), z,
                                                        x, y, z, lower);
            break;
        case BLOCK_MUTATION_SOUND: {
            const mc_registry_string *name = NULL;
            e->site.pc = block->kind == MC_BLOCK_BUTTON ? 79u : 81u;
            if (mc_registry_runtime_literal_ascii(e->work->registry, "random.click", &name,
                                                  &e->registry) != MC_REGISTRY_OK) {
                registry_failed(e);
                break;
            }
            e->site.pc = block->kind == MC_BLOCK_BUTTON ? 85u : 97u;
            completed =
                mc_world_mutation_sound(world, (double)x + 0.5, (double)y + 0.5, (double)z + 0.5,
                                        name, 0.3f, argument > 0 ? 0.6f : 0.5f, lower);
            break;
        }
        case BLOCK_MUTATION_NEIGHBORS:
            completed = mc_world_mutation_neighbors_with_code(e->work->block_code_classes, world, x,
                                                              y, z, block->fields.bn, lower);
            break;
        case BLOCK_MUTATION_DROP:
            completed = mc_world_mutation_drop(world, block, x, y, z, argument, lower);
            break;
        case BLOCK_MUTATION_REMOVE:
            completed =
                mc_world_runtime_piston_set(e->work->block_code_classes, world, x, y, z, 0, false,
                                            0, true, &ignored, lower) == MC_WORLD_STORAGE_OK;
            break;
    }
    mc_world_runtime_call_leave(world);
    if (!completed && e->status == MC_WORLD_STORAGE_OK) {
        fail(e, lower->status, lower->operation, true);
        e->cause = lower->cause;
        e->registry = lower->registry;
        if (e->registry.status != MC_REGISTRY_OK)
            registry_failed_in(e, mc_world_runtime_registry(world));
    }
    if (!capture(e)) {
        if (e->status == MC_WORLD_STORAGE_OK)
            fail(e, e->cleanup.status, e->cleanup.operation, true);
        return false;
    }
    if (!completed)
        classify_receipts(e);
    return completed;
}

static bool switch_change_power(mc_world_placement_error *e, const mc_block *block,
                                mc_world_runtime *world, int32_t x, int32_t y, int32_t z,
                                int32_t orientation, int32_t powered) {
    const bool button = block->kind == MC_BLOCK_BUTTON;
    e->site.pc = button ? 44u : 46u;
    if (!block_mutation_call(e, block, world, x, y, z, orientation + powered,
                             BLOCK_MUTATION_METADATA))
        return false;
    e->site.pc = button ? 56u : 58u;
    if (!block_mutation_call(e, block, world, x, y, z, 0, BLOCK_MUTATION_RANGE))
        return false;
    if (!block_mutation_call(e, block, world, x, y, z, powered, BLOCK_MUTATION_SOUND))
        return false;
    e->site.pc = button ? 97u : 109u;
    if (!block_mutation_call(e, block, world, x, y, z, 0, BLOCK_MUTATION_NEIGHBORS))
        return false;
    const int32_t xs[] = {mc_java_i32_sub(x, 1), mc_java_i32_add(x, 1), x, x};
    const int32_t zs[] = {z, z, mc_java_i32_sub(z, 1), mc_java_i32_add(z, 1)};
    e->site.pc = button ? 203u : 215u;
    const bool wall = orientation >= 1 && orientation <= 4;
    if (wall)
        e->site.pc = (button ? 117u : 129u) + 23u * (unsigned int)(orientation - 1);
    if (!block_mutation_call(e, block, world, wall ? xs[(size_t)(orientation - 1)] : x,
                             wall ? y : mc_java_i32_sub(y, 1),
                             wall ? zs[(size_t)(orientation - 1)] : z, 0, BLOCK_MUTATION_NEIGHBORS))
        return false;
    return true;
}
