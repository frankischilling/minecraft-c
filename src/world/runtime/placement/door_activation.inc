/* A malformed column may contain many consecutive upper halves. Java descends
 * through each matching Block. Preserve the reached queries past the eight
 * ordinary public slots until the enclosing interaction is retired. */
static bool door_activation_query(mc_world_placement_error *e, mc_world_runtime *world, int32_t x,
                                  int32_t y, int32_t z, bool metadata, int32_t *out) {
    if (e->query_count < PLACEMENT_QUERIES)
        return value_get(e, world, e->query_count, x, y, z, metadata, out);
    door_query *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        fail(e, MC_WORLD_STORAGE_ALLOCATION_FAILED, "Door activation query", true);
        return false;
    }
    node->previous = e->work->extra_door_queries;
    e->work->extra_door_queries = node;
    return query_value(e, world, &node->value, x, y, z, metadata, out);
}

static bool door_activate(mc_world_placement_error *e, const mc_block *block,
                          mc_world_runtime *world, int32_t x, int32_t y, int32_t z,
                          mc_entity *player) {
    bool upper = false;
    int32_t metadata, id;
    for (;;) {
        e->site = site("le", "a", "(Lfd;IIILgs;)Z", 4);
        mc_material *iron = NULL;
        if (mc_registry_material_get(block->classes, MC_MATERIAL_f, &iron, &e->registry) !=
            MC_REGISTRY_OK) {
            registry_failed_in(e, block->classes);
            return false;
        }
        if (block->fields.bA == iron) {
            e->site.pc = upper ? 62u : 11u;
            return true;
        }
        e->site.pc = 17;
        if (!door_activation_query(e, world, x, y, z, true, &metadata))
            return false;
        if ((metadata & 8) == 0)
            break;
        e->site.pc = 37;
        y = mc_java_i32_sub(y, 1);
        if (!door_activation_query(e, world, x, y, z, false, &id))
            return false;
        if (id != block->fields.bn) {
            e->site.pc = 62;
            return true;
        }
        upper = true;
        e->caller = site("le", "a", "(Lfd;IIILgs;)Z", 57);
    }
    const int32_t above = mc_java_i32_add(y, 1);
    e->site.pc = 70;
    if (!door_activation_query(e, world, x, above, z, false, &id))
        return false;
    if (id == block->fields.bn) {
        e->site.pc = 94;
        if (!block_mutation_call(e, block, world, x, above, z, (metadata ^ 4) + 8,
                                 BLOCK_MUTATION_METADATA))
            return false;
    }
    e->site.pc = 106;
    if (!block_mutation_call(e, block, world, x, y, z, metadata ^ 4, BLOCK_MUTATION_METADATA))
        return false;
    e->site.pc = 120;
    if (!block_mutation_call(e, block, world, x, y, z, 1, BLOCK_MUTATION_RANGE))
        return false;
    e->site.pc = 134;
    mc_world_auxiliary_error *effect = calloc(1, sizeof(*effect));
    if (effect == NULL) {
        fail(e, MC_WORLD_STORAGE_ALLOCATION_FAILED, "Door auxiliary effect diagnostic", true);
        return false;
    }
    e->door_effect = e->work->door_effect = effect;
    if (mc_world_runtime_auxiliary_effect(world, player, 1003, x, y, z, 0, effect) !=
        MC_WORLD_STORAGE_OK) {
        fail(e, effect->status, effect->operation, effect->native_policy);
        e->cause = effect->cause;
        e->source_exception = effect->source_exception;
        e->exception_class = effect->exception_class;
        if (capture(e))
            classify_receipts(e);
        return false;
    }
    e->site.pc = upper ? 62u : 138u;
    return true;
}
