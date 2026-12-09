/* Actual QZ.a(Stack,World,Player)Stack. Every child uses the same evaluated
 * World argument. Sound may change its live B field before the remote test. */
struct mc_item_use_bow_work {
    mc_inventory_consume_error inventory;
    mc_entity_error allocation;
    mc_arrow_error arrow;
    mc_world_entity_error publication;
    mc_world_movement_error sound;
};

static void bow_at(mc_item_use_call *c, unsigned int pc) {
    at(c, "qz", use_air_descriptor, pc);
    c->error.child = (mc_item_use_site){0};
}

static bool bow_capture(mc_item_use_call *c) {
    if (c->bow == NULL)
        return true;
    return receipt(c, &c->bow->sound.world_access_failure,
                   c->bow->sound.status != MC_WORLD_STORAGE_OK) &&
           receipt(c, &c->bow->publication.world_access_failure,
                   c->bow->publication.status != MC_WORLD_STORAGE_OK);
}

static void bow_dispose(mc_item_use_call *c) {
    mc_entity_release(c->state.bow.arrow);
    c->state.bow.arrow = NULL;
    free(c->bow);
}

static bool bow_floating(mc_item_use_call *c, unsigned int pc) {
    bow_at(c, pc);
    return (_mm_getcsr() & 0xffc0u) == 0x1f80u ||
           fail(c, MC_ITEM_USE_FLOATING, "Bow reached floating environment", true);
}

static bool bow_inventory(mc_item_use_call *c) {
    mc_item_use_bow_state *const b = &c->state.bow;
    bow_at(c, 1);
    if (c->state.player == NULL)
        return source_null(c, "Bow null Player inventory field receiver");
    if (!hold_player(c, "Bow reached Player occurrence"))
        return false;
    if (!mc_entity_is_kind(c->state.player, MC_ENTITY_CLASS_KIND_LOCAL_PLAYER))
        return fail(c, MC_ITEM_USE_PLAYER, "Bow actual concrete Player storage", true);
    mc_inventory_player *const inventory = c->state.player->local_player->fields.player.c;
    b->inventory_identity = (uintptr_t)inventory;
    const mc_item *arrow = NULL;
    bow_at(c, 4);
    if (mc_registry_item_static_get(c->state.registry, "j", &arrow, &c->error.registry) !=
        MC_REGISTRY_OK)
        return registry_failed(c);
    bow_at(c, 7);
    if (arrow == NULL)
        return source_null(c, "Bow actual Arrow Item ID field receiver");
    b->arrow_id = arrow->fields.bf;
    bow_at(c, 10);
    if (inventory == NULL)
        return source_null(c, "Bow null Inventory consume receiver");
    c->error.bow_inventory = &c->bow->inventory;
    bool consumed = false;
    const mc_inventory_status status =
        mc_inventory_player_consume(inventory, b->arrow_id, &consumed, &c->bow->inventory);
    const mc_inventory_consume_error *const e = &c->bow->inventory;
    b->slot = e->slot;
    b->count_before = e->count_before;
    b->count_after = e->count_after;
    b->count_stored = e->count_stored;
    b->slot_cleared = e->slot_cleared;
    if (status != MC_INVENTORY_OK) {
        c->error.child =
            site(e->site.class_name, e->site.method, e->site.descriptor, (unsigned int)e->site.pc);
        c->error.source_exception = e->cause.source_exception;
        c->error.source_error = e->cause.source_error;
        c->error.exception_class = e->cause.exception_class;
        return fail(c,
                    status == MC_INVENTORY_NULL_REFERENCE ? MC_ITEM_USE_SOURCE_NULL
                    : status == MC_INVENTORY_LIMIT        ? MC_ITEM_USE_LIMIT
                    : status == MC_INVENTORY_BUSY         ? MC_ITEM_USE_BUSY
                                                          : MC_ITEM_USE_PLAYER,
                    e->cause.operation, e->native_policy);
    }
    b->inventory_returned = true;
    b->consumed = consumed;
    return true;
}

static bool bow_sound(mc_item_use_call *c) {
    mc_item_use_bow_state *const b = &c->state.bow;
    const mc_registry_string *name = NULL;
    bow_at(c, 18);
    if (mc_registry_runtime_literal_ascii(c->state.registry, "random.bow", &name,
                                          &c->error.registry) != MC_REGISTRY_OK)
        return registry_failed(c);
    mc_java_random *random = NULL;
    bow_at(c, 22);
    if (mc_registry_item_b_get(c->state.registry, &random, &c->error.registry) != MC_REGISTRY_OK)
        return registry_failed(c);
    bow_at(c, 25);
    if (random == NULL)
        return source_null(c, "Bow actual GM.b Random receiver");
    b->item_random_captured = true;
    b->item_random_before = *random;
    b->item_random_value = mc_java_random_next_float(random);
    b->item_random_after = *random;
    if (!bow_floating(c, 30))
        return false;
    float pitch = multiply(b->item_random_value, .4f);
    if (!bow_floating(c, 33))
        return false;
    pitch = add(pitch, .8f);
    if (!bow_floating(c, 34))
        return false;
    c->state.pitch = divide(1.f, pitch);
    c->state.volume = 1.f;
    bow_at(c, 35);
    b->sound_invoked = true;
    if (!hold_world(c))
        return false;
    c->error.bow_sound = &c->bow->sound;
    const mc_world_storage_status status = mc_world_runtime_entity_sound(
        c->state.world, c->state.player, name, c->state.volume, c->state.pitch, &c->bow->sound);
    if (status != MC_WORLD_STORAGE_OK) {
        const mc_world_movement_error *const e = &c->bow->sound;
        c->error.world = e->cause;
        c->error.child = site("fd", "a", "(Lsn;Ljava/lang/String;FF)V", e->bytecode);
        if (e->source_null || e->world_access_fault != MC_WORLD_ACCESS_SOURCE_FAULT_NONE)
            source_null(c, e->operation);
        else
            fail(c, MC_ITEM_USE_WORLD, e->operation, true);
    } else {
        b->sound_returned = c->state.sound_returned = true;
    }
    return captured(c) && status == MC_WORLD_STORAGE_OK;
}

static bool bow_arrow(mc_item_use_call *c) {
    mc_item_use_bow_state *const b = &c->state.bow;
    bow_at(c, 46);
    c->error.bow_entity = &c->bow->allocation;
    mc_entity_classes *entities = c->state.registry->entities;
    const mc_entity_status allocated = mc_arrow_allocate(entities, &b->arrow, &c->bow->allocation);
    if (allocated != MC_ENTITY_OK)
        return fail(c,
                    allocated == MC_ENTITY_ALLOCATION_FAILED ? MC_ITEM_USE_ALLOCATION
                    : allocated == MC_ENTITY_LIMIT           ? MC_ITEM_USE_LIMIT
                                                             : MC_ITEM_USE_PLAYER,
                    c->bow->allocation.operation, true);
    b->allocated = true;
    bow_at(c, 52);
    b->constructor_invoked = true;
    if (c->state.math != NULL) {
        if (mc_math_classes_retain(c->state.math, &c->error.math) != MC_MATH_CLASS_OK)
            return fail(c, MC_ITEM_USE_MATH, c->error.math.operation, true);
        c->math_held = true;
    }
    c->error.bow_arrow = &c->bow->arrow;
    const mc_entity_status constructed = mc_arrow_construct_living(
        b->arrow, c->state.world, c->state.player, c->state.math, &c->bow->arrow);
    if (constructed != MC_ENTITY_OK) {
        const mc_arrow_error *const e = &c->bow->arrow;
        c->error.child = site(e->site.class_name, e->site.method, e->site.descriptor,
                              e->site.pc < 0 ? 0u : (unsigned int)e->site.pc);
        c->error.source_exception = e->source_exception;
        c->error.exception_class = e->exception_class;
        return fail(c,
                    constructed == MC_ENTITY_ALLOCATION_FAILED ? MC_ITEM_USE_ALLOCATION
                    : constructed == MC_ENTITY_LIMIT           ? MC_ITEM_USE_LIMIT
                    : constructed == MC_ENTITY_UNSUPPORTED_FP  ? MC_ITEM_USE_FLOATING
                                                               : MC_ITEM_USE_PLAYER,
                    e->operation, e->native_policy);
    }
    b->constructor_returned = true;
    bow_at(c, 55);
    b->publication_invoked = true;
    c->error.bow_publication = &c->bow->publication;
    bool published = false;
    const mc_world_storage_status status =
        mc_world_runtime_insert_entity(c->state.world, b->arrow, &published, &c->bow->publication);
    if (status != MC_WORLD_STORAGE_OK) {
        const mc_world_entity_error *const e = &c->bow->publication;
        c->error.world = e->cause;
        c->error.child = site("fd", "b", "(Lsn;)Z", e->bytecode);
        fail(c, MC_ITEM_USE_WORLD, e->operation, true);
    } else {
        b->publication_returned = true;
        b->publication_result = published;
    }
    return captured(c) && status == MC_WORLD_STORAGE_OK;
}

static bool bow(mc_item_use_call *c) {
    c->state.bow.entered = true;
    c->state.bow.slot = -1;
    c->bow = calloc(1, sizeof(*c->bow));
    if (c->bow == NULL)
        return fail(c, MC_ITEM_USE_ALLOCATION, "Bow reached child diagnostics", true);
    if (!bow_inventory(c))
        return false;
    if (c->state.bow.consumed) {
        if (!bow_sound(c))
            return false;
        bow_at(c, 39);
        c->state.bow.remote_read = true;
        c->state.bow.remote = c->state.world->fields.B;
        if (!c->state.bow.remote && !bow_arrow(c))
            return false;
    }
    bow_at(c, 59);
    if (!return_same_stack(c, "Bow same-Stack return occurrence"))
        return false;
    bow_at(c, 60);
    return true;
}
