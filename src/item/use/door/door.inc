struct mc_item_use_door_work {
    mc_world_solid_support_detail *supports[4];
    size_t support_count;
};

static void door_at(mc_item_use_call *c, unsigned int pc) {
    at(c, "hu", use_block_descriptor, pc);
    c->error.child = (mc_item_use_site){0};
}

static bool door_capture(mc_item_use_call *c) {
    if (c->door == NULL)
        return true;
    for (size_t i = 0; i < c->door->support_count; ++i) {
        mc_world_solid_support_detail *d = c->door->supports[i];
        if (!publication(c, &d->access.batch, &d->access.tile_entity,
                         d->error.status != MC_WORLD_STORAGE_OK) ||
            !copy_source(c, &d->access.query.source_chunk))
            return false;
    }
    return true;
}

static void door_dispose(mc_item_use_call *c) {
    if (c->door == NULL)
        return;
    for (size_t i = 0; i < c->door->support_count; ++i)
        free(c->door->supports[i]);
    free(c->door);
}

static bool door_support(mc_item_use_call *c, unsigned int pc, int32_t x, int32_t y, int32_t z,
                         bool *out) {
    door_at(c, pc);
    if (!hold_world(c) || !captured(c))
        return false;
    if (c->door == NULL) {
        c->door = calloc(1, sizeof(*c->door));
        if (c->door == NULL)
            return fail(c, MC_ITEM_USE_ALLOCATION, "Door reached support owner", true);
    }
    if (c->door->support_count == 4 || c->source_epoch == SIZE_MAX)
        return fail(c, MC_ITEM_USE_LIMIT, "Door reached support diagnostic extent", true);
    mc_world_solid_support_detail *d = calloc(1, sizeof(*d));
    if (d == NULL)
        return fail(c, MC_ITEM_USE_ALLOCATION, "Door reached support diagnostic", true);
    c->door->supports[c->door->support_count++] = d;
    ++c->source_epoch;
    c->error.support = &d->error;
    c->error.support_access = &d->access;
    const mc_world_storage_status entered =
        mc_world_runtime_call_enter(c->state.world, &c->error.world);
    if (entered != MC_WORLD_STORAGE_OK)
        return fail(c, MC_ITEM_USE_WORLD, c->error.world.operation, true);
    const mc_world_storage_status status =
        mc_world_solid_support_detailed_held(c->state.world, x, y, z, out, d);
    mc_world_runtime_call_leave(c->state.world);
    if (status != MC_WORLD_STORAGE_OK) {
        c->error.world = d->error.cause;
        c->error.registry = d->error.registry;
        c->error.child = site("fd", "h", "(III)Z", d->error.bytecode);
        fail(c, MC_ITEM_USE_WORLD, d->error.operation, true);
        if (d->error.source_null || d->access.query.source_null)
            source_null(c, d->error.operation);
        else if (d->error.registry.status != MC_REGISTRY_OK) {
            mc_item_render_throwable throwable;
            mc_item_render_registry_classification(mc_world_runtime_registry(c->state.world),
                                                   &c->error.registry, &throwable,
                                                   &c->error.exception_class);
            c->error.source_exception = throwable == MC_ITEM_RENDER_SOURCE_EXCEPTION;
            c->error.source_error = throwable == MC_ITEM_RENDER_SOURCE_ERROR;
            c->error.native_policy = throwable == MC_ITEM_RENDER_NO_THROWABLE;
        }
    }
    return captured(c) && status == MC_WORLD_STORAGE_OK;
}

static bool door_orientation(mc_item_use_call *c) {
    mc_item_use_state *s = &c->state;
    door_at(c, 52);
    if (s->player == NULL)
        return source_null(c, "HU actual null Player yaw field");
    if (!hold_player(c, "HU reached Player yaw occurrence"))
        return false;
    const float yaw = s->player->base.yaw;
    door_at(c, 55);
    if ((_mm_getcsr() & 0xffc0u) != 0x1f80u)
        return fail(c, MC_ITEM_USE_FLOATING, "HU reached yaw floating environment", true);
    const float rotated = add(yaw, 180.0f);
    const float multiplied = multiply(rotated, 4.0f);
    const float divided = divide(multiplied, 360.0f);
    const double argument = _mm_cvtsd_f64(_mm_sub_sd(_mm_set_sd((double)divided), _mm_set_sd(.5)));
    door_at(c, 69);
    if (s->math == NULL)
        return fail(c, MC_ITEM_USE_MATH, "HU reached defining Math namespace", true);
    if (mc_math_classes_retain(s->math, &c->error.math) != MC_MATH_CLASS_OK)
        return fail(c, MC_ITEM_USE_MATH, c->error.math.operation, true);
    c->math_held = true;
    if (mc_math_classes_ensure(s->math, &c->error.math) != MC_MATH_CLASS_OK) {
        c->error.child =
            site("in", "<clinit>", "()V",
                 c->error.math.source_pc < 0 ? 0u : (unsigned int)c->error.math.source_pc);
        return fail(c, MC_ITEM_USE_MATH, c->error.math.operation, true);
    }
    mc_item_use_door_state *d = &s->door;
    d->direction = (int32_t)((uint32_t)mc_math_floor_double(argument) & 3u);
    d->offset_x = d->direction == 1 ? -1 : d->direction == 3 ? 1 : 0;
    d->offset_z = d->direction == 0 ? 1 : d->direction == 2 ? -1 : 0;
    return true;
}

static bool door_hinge(mc_item_use_call *c) {
    mc_item_use_state *s = &c->state;
    mc_item_use_door_state *d = &s->door;
    const int32_t nx = mc_java_i32_sub(s->target_x, d->offset_x),
                  nz = mc_java_i32_sub(s->target_z, d->offset_z),
                  px = mc_java_i32_add(s->target_x, d->offset_x),
                  pz = mc_java_i32_add(s->target_z, d->offset_z),
                  upper_y = mc_java_i32_add(s->target_y, 1);
    const unsigned int support_pcs[] = {130, 156, 183, 209};
    for (size_t i = 0; i < 4; ++i) {
        bool solid;
        if (!door_support(c, support_pcs[i], i < 2 ? nx : px, (i & 1u) == 0 ? s->target_y : upper_y,
                          i < 2 ? nz : pz, &solid))
            return false;
        if (i < 2)
            d->negative_solid += solid ? 1 : 0;
        else
            d->positive_solid += solid ? 1 : 0;
    }
    int32_t id;
    if (!query_xyz_at(c, "hu", 236, nx, s->target_y, nz, &id))
        return false;
    d->negative_door = id == s->captured_block->fields.bn;
    if (!d->negative_door) {
        if (!query_xyz_at(c, "hu", 262, nx, upper_y, nz, &id))
            return false;
        d->negative_door = id == s->captured_block->fields.bn;
    }
    if (!query_xyz_at(c, "hu", 293, px, s->target_y, pz, &id))
        return false;
    d->positive_door = id == s->captured_block->fields.bn;
    if (!d->positive_door) {
        if (!query_xyz_at(c, "hu", 319, px, upper_y, pz, &id))
            return false;
        d->positive_door = id == s->captured_block->fields.bn;
    }
    d->flipped = (d->negative_door && !d->positive_door) || d->positive_solid > d->negative_solid;
    s->metadata = d->direction;
    if (d->flipped)
        s->metadata = (int32_t)((uint32_t)mc_java_i32_sub(s->metadata, 1) & 3u) + 4;
    s->metadata_returned = true;
    return true;
}

static bool door_mutation_prepare(mc_item_use_call *c) {
    if (!captured(c))
        return false;
    if (c->source_epoch == SIZE_MAX)
        return fail(c, MC_ITEM_USE_LIMIT, "Door World invocation identity", true);
    ++c->source_epoch;
    if (c->mutation == NULL) {
        c->mutation = malloc(sizeof(*c->mutation));
        if (c->mutation == NULL)
            return fail(c, MC_ITEM_USE_ALLOCATION, "Door reached mutation diagnostic", true);
    }
    mc_world_mutation_error_init(c->mutation);
    c->error.mutation = c->mutation;
    return true;
}

static bool door_set(mc_item_use_call *c, bool upper) {
    mc_item_use_state *s = &c->state;
    door_at(c, upper ? 424u : 401u);
    s->block_id = s->captured_block->fields.bn;
    if (!door_mutation_prepare(c))
        return false;
    s->setter_returned = false;
    const mc_world_storage_status status = mc_world_runtime_piston_set(
        c->context.world_code_classes, s->world, s->target_x,
        upper ? mc_java_i32_add(s->target_y, 1) : s->target_y, s->target_z, s->block_id, true,
        upper ? mc_java_i32_add(s->metadata, 8) : s->metadata, true, &s->setter_value, c->mutation);
    if (status != MC_WORLD_STORAGE_OK)
        world_failed(c, c->mutation, "b", "(IIIII)Z");
    else {
        s->setter_returned = true;
        if (upper) {
            s->door.upper_setter_returned = true;
            s->door.upper_setter_value = s->setter_value;
        } else {
            s->door.lower_setter_returned = true;
            s->door.lower_setter_value = s->setter_value;
        }
    }
    return captured(c) && status == MC_WORLD_STORAGE_OK;
}

static bool door_notify(mc_item_use_call *c, bool upper) {
    mc_item_use_state *s = &c->state;
    door_at(c, upper ? 462u : 445u);
    s->block_id = s->captured_block->fields.bn;
    if (!door_mutation_prepare(c))
        return false;
    const mc_world_storage_status entered = mc_world_runtime_call_enter(s->world, &c->error.world);
    if (entered != MC_WORLD_STORAGE_OK)
        return fail(c, MC_ITEM_USE_WORLD, c->error.world.operation, true);
    const bool completed =
        mc_world_mutation_neighbors_with_code(c->context.world_code_classes, s->world, s->target_x,
                                              upper ? mc_java_i32_add(s->target_y, 1) : s->target_y,
                                              s->target_z, s->block_id, c->mutation);
    mc_world_runtime_call_leave(s->world);
    if (!completed) {
        world_failed(c, c->mutation, "i", "(IIII)V");
        if (!c->error.query_provider_null)
            c->error.child.pc = c->mutation->neighbor_call_bytecode;
    } else if (upper)
        s->door.upper_notification_returned = true;
    else
        s->door.lower_notification_returned = true;
    return captured(c) && completed;
}

/* Actual HU.a. Its setter Booleans are discarded and World.o is cleared only
 * after both invocations return. The source has no placement-sound call. */
static bool door(mc_item_use_call *c) {
    mc_item_use_state *s = &c->state;
    s->door.entered = true;
    if (s->face != 1) {
        door_at(c, 7);
        return true;
    }
    s->target_y = mc_java_i32_add(s->target_y, 1);
    door_at(c, 11);
    const mc_material *const material = s->item->subtype.hu.a;
    door_at(c, 15);
    mc_material *wood = NULL;
    if (mc_registry_material_get(s->registry, MC_MATERIAL_d, &wood, &c->error.registry) !=
        MC_REGISTRY_OK)
        return registry_failed(c);
    const bool wooden = material == wood;
    door_at(c, wooden ? 21u : 29u);
    if (mc_registry_block_static_get(s->registry, wooden ? "aF" : "aM", &s->captured_block,
                                     &c->error.registry) != MC_REGISTRY_OK)
        return registry_failed(c);
    door_at(c, 43);
    if (s->captured_block == NULL)
        return source_null(c, "HU actual null Door can-place receiver");
    s->predicate_entered = true;
    c->error.placement = &c->predicate;
    if (mc_world_block_can_place_base(s->registry, s->captured_block, s->world, s->target_x,
                                      s->target_y, s->target_z, &s->can_place,
                                      &c->predicate) != MC_WORLD_STORAGE_OK)
        return placement_failed(c, &c->predicate);
    s->predicate_returned = true;
    if (!s->can_place) {
        door_at(c, 50);
        return true;
    }
    if (!door_orientation(c) || !door_hinge(c))
        return false;
    door_at(c, 384);
    if (!hold_world(c))
        return false;
    s->world->fields.o = true;
    s->door.suppression_set = true;
    if (!door_set(c, false) || !door_set(c, true))
        return false;
    door_at(c, 430);
    s->world->fields.o = false;
    s->door.suppression_cleared = true;
    if (!door_notify(c, false) || !door_notify(c, true))
        return false;
    door_at(c, 467);
    if (s->stack == NULL)
        return source_null(c, "HU actual null Stack count field");
    c->error.stack = mc_item_stack_source_count_get(s->stack, &s->count_before);
    if (c->error.stack != MC_ITEM_STACK_OK)
        return fail(c, MC_ITEM_USE_STACK, "HU reached actual Stack count field", true);
    s->count_read = true;
    s->count_after = mc_java_i32_sub(s->count_before, 1);
    door_at(c, 472);
    c->error.stack = mc_item_stack_source_count_set(s->stack, s->count_after);
    if (c->error.stack != MC_ITEM_STACK_OK)
        return fail(c, MC_ITEM_USE_STACK, "HU actual Stack count store", true);
    s->count_stored = true;
    s->result = true;
    door_at(c, 476);
    return true;
}
