static bool lever_placed_face(mc_world_placement_error *e, const mc_block *block,
                              mc_world_runtime *world, int32_t x, int32_t y, int32_t z,
                              int32_t face) {
    e->site = site("xr", "e", "(Lfd;IIII)V", 5);
    int32_t metadata;
    if (!value_get(e, world, 0, x, y, z, true, &metadata))
        return false;
    const int32_t powered = (int32_t)((uint32_t)metadata & 8u);
    int32_t orientation = -1;
    if (face >= 1 && face <= 5) {
        const int32_t xs[] = {x, x, x, mc_java_i32_add(x, 1), mc_java_i32_sub(x, 1)};
        const int32_t ys[] = {mc_java_i32_sub(y, 1), y, y, y, y};
        const int32_t zs[] = {z, mc_java_i32_add(z, 1), mc_java_i32_sub(z, 1), z, z};
        const unsigned int pcs[] = {40, 71, 93, 115, 137};
        const size_t i = (size_t)(face - 1);
        e->site.pc = pcs[i];
        bool supported;
        if (!torch_solid(e, world, xs[i], ys[i], zs[i], &supported))
            return false;
        if (supported) {
            if (face == 1) {
                e->site.pc = 52;
                if (world->fields.r == NULL) {
                    null_reference(e, "Lever actual World Random nextInt null receiver");
                    return false;
                }
                int32_t choice;
                (void)mc_java_random_next_bounded(world->fields.r, 2, &choice);
                orientation = 5 + choice;
            } else {
                orientation = 6 - face;
            }
        }
    }
    if (orientation == -1) {
        e->site.pc = 163;
        if (!value_get(e, world, 1, x, y, z, true, &metadata))
            return false;
        e->site.pc = 166;
        if (!block_mutation_call(e, block, world, x, y, z, metadata, BLOCK_MUTATION_DROP))
            return false;
        e->site.pc = 175;
        if (!block_mutation_call(e, block, world, x, y, z, 0, BLOCK_MUTATION_REMOVE))
            return false;
        e->site.pc = 179;
        return true;
    }
    e->site.pc = 190;
    if (!block_mutation_call(e, block, world, x, y, z, orientation + powered,
                             BLOCK_MUTATION_METADATA))
        return false;
    e->site.pc = 193;
    return true;
}

static bool lever_activate(mc_world_placement_error *e, const mc_block *block,
                           mc_world_runtime *world, int32_t x, int32_t y, int32_t z) {
    e->site = site("xr", "a", "(Lfd;IIILgs;)Z", 1);
    if (!hold_world(e, world))
        return false;
    e->remote_read = true;
    e->remote = world->fields.B;
    if (e->remote) {
        e->site.pc = 8;
        return true;
    }
    e->site.pc = 14;
    int32_t metadata;
    if (!value_get(e, world, 0, x, y, z, true, &metadata))
        return false;
    const int32_t orientation = (int32_t)((uint32_t)metadata & 7u);
    const int32_t powered = 8 - (int32_t)((uint32_t)metadata & 8u);
    if (!switch_change_power(e, block, world, x, y, z, orientation, powered))
        return false;
    e->site.pc = 219;
    return true;
}
