/* Client oi.e(World, face) falls back to the first solid wall, or orientation
 * one when none of the four walls supports the Button. The powered bit survives. */
static bool button_placed_face(mc_world_placement_error *e, const mc_block *block,
                               mc_world_runtime *world, int32_t x, int32_t y, int32_t z,
                               int32_t face) {
    e->site = site("oi", "e", "(Lfd;IIII)V", 5);
    int32_t metadata;
    if (!value_get(e, world, 0, x, y, z, true, &metadata))
        return false;
    const int32_t xs[] = {mc_java_i32_sub(x, 1), mc_java_i32_add(x, 1), x, x};
    const int32_t zs[] = {z, z, mc_java_i32_sub(z, 1), mc_java_i32_add(z, 1)};
    int32_t orientation = 1;
    bool supported = false;
    if (face >= 2 && face <= 5) {
        const int32_t i = 5 - face;
        e->site.pc = 37u + 25u * (unsigned int)(face - 2);
        if (!torch_solid(e, world, xs[i], y, zs[i], &supported))
            return false;
        if (supported)
            orientation = i + 1;
    }
    if (!supported) {
        e->caller = site("oi", "e", "(Lfd;IIII)V", 130);
        e->site = site("oi", "h", "(Lfd;III)I", 0);
        for (int32_t i = 0; i < 4; ++i) {
            e->site.pc = 7u + 15u * (unsigned int)i;
            if (!torch_solid(e, world, xs[i], y, zs[i], &supported))
                return false;
            if (supported) {
                orientation = i + 1;
                break;
            }
        }
    }
    e->site = site("oi", "e", "(Lfd;IIII)V", 145);
    if (!block_mutation_call(e, block, world, x, y, z, orientation + (metadata & 8),
                             BLOCK_MUTATION_METADATA))
        return false;
    e->site.pc = 148;
    return true;
}

static bool button_activate(mc_world_placement_error *e, const mc_block *block,
                            mc_world_runtime *world, int32_t x, int32_t y, int32_t z) {
    e->site = site("oi", "a", "(Lfd;IIILgs;)Z", 5);
    int32_t metadata;
    if (!value_get(e, world, 0, x, y, z, true, &metadata))
        return false;
    if ((metadata & 8) != 0) {
        e->site.pc = 33;
        return true;
    }
    if (!switch_change_power(e, block, world, x, y, z, metadata & 7, 8))
        return false;

    e->site.pc = 219;
    mc_world_schedule_error *schedule = malloc(sizeof(*schedule));
    if (schedule == NULL) {
        fail(e, MC_WORLD_STORAGE_ALLOCATION_FAILED, "Button scheduled release diagnostic", true);
        return false;
    }
    e->work->schedule = schedule;
    e->schedule = schedule;
    /* oi.e() returns 20. The World owns immediate and deferred tick behavior. */
    if (mc_world_runtime_schedule_in_place(world, x, y, z, block->fields.bn, 20, schedule) !=
        MC_WORLD_STORAGE_OK) {
        fail(e, schedule->status, schedule->operation, true);
        e->cause = schedule->cause;
        e->registry = schedule->registry;
        if (e->registry.status != MC_REGISTRY_OK)
            registry_failed_in(e, mc_world_runtime_registry(world));
        if (capture(e))
            classify_receipts(e);
        return false;
    }
    e->site.pc = 223;
    return true;
}
