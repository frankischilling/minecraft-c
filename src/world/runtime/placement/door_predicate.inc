/* Actual client LE.a(World,III)Z. Both cell tests are invokespecial UU.a,
 * so neither dispatches the Door predicate again or checks Entity collision. */
static bool door_predicate(mc_world_placement_error *e, mc_world_runtime *world, int32_t x,
                           int32_t y, int32_t z, size_t query_index, bool *out) {
    bool value = false;
    if (y >= 127) {
        e->base.pc = 7;
        goto returned;
    }
    e->site.pc = e->base.pc = 15;
    if (!torch_solid(e, world, x, mc_java_i32_sub(y, 1), z, &value))
        return false;
    if (value) {
        e->base.pc = 27;
        if (!uu_predicate(e, world, x, y, z, query_index, &value))
            return false;
    }
    if (value) {
        e->base.pc = 41;
        if (!uu_predicate(e, world, x, mc_java_i32_add(y, 1), z, query_index + 1, &value))
            return false;
    }
    e->base.pc = 52;
returned:
    e->site = e->base;
    e->base_returned = e->predicate_returned = true;
    e->base_value = *out = value;
    return true;
}
