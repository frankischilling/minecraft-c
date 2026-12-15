static void bj_init(bow_json *json) {
    json->length = 0;
    json->good = true;
    json->bytes[0] = 0;
}

static void bj_put(bow_json *json, const char *format, ...) {
    if (!json->good)
        return;
    va_list args;
    va_start(args, format);
    const int n =
        vsnprintf(json->bytes + json->length, sizeof(json->bytes) - json->length, format, args);
    va_end(args);
    if (n < 0 || (size_t)n >= sizeof(json->bytes) - json->length)
        json->good = false;
    else
        json->length += (size_t)n;
}

static const char *bz(bool value) {
    return value ? "true" : "false";
}

static uint32_t bf(float value) {
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static uint64_t bd(double value) {
    uint64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void bow_random_json(bow_json *json, const mc_java_random *random) {
    if (random == NULL) {
        bj_put(json, "null");
        return;
    }
    bj_put(json, "[\"%016" PRIx64 "\",%s,\"%016" PRIx64 "\"]", random->state,
           bz(random->have_next_next_gaussian), bd(random->next_next_gaussian));
}

static void bow_stack_json(bow_json *json, const mc_item_stack *stack) {
    if (stack == NULL) {
        bj_put(json, "null");
        return;
    }
    mc_item_stack_fields fields;
    if (mc_item_stack_fields_get(stack, &fields) != MC_ITEM_STACK_OK) {
        json->good = false;
        return;
    }
    bj_put(json, "{\"id\":%d,\"count\":%d,\"animation\":%d,\"damage\":%d}", fields.id, fields.count,
           fields.animation, fields.damage);
}

static void bow_slots_json(bow_json *json, const bow_observer *o, mc_item_stack *const *slots,
                           size_t count) {
    if (slots == NULL) {
        bj_put(json, "null");
        return;
    }
    bj_put(json, "[");
    bool first_slot = true;
    for (size_t i = 0; i < count; ++i) {
        if (slots[i] == NULL)
            continue;
        bj_put(json, "%s{\"slot\":%zu,\"value\":", first_slot ? "" : ",", i);
        bow_stack_json(json, slots[i]);
        bj_put(json, ",\"bow\":%s,\"one\":%s,\"two\":%s}", bz(slots[i] == o->bow),
               bz(slots[i] == o->one), bz(slots[i] == o->two));
        first_slot = false;
    }
    bj_put(json, "]");
}

static bool bow_world_contains(mc_world_runtime *world, mc_entity *entity) {
    for (size_t i = 0; i < world->fields.b->count; ++i)
        if (world->fields.b->items[i] == entity)
            return true;
    return false;
}

static bool bow_chunk_contains(mc_world_chunk *chunk, mc_entity *entity) {
    if (chunk == NULL || chunk->m == NULL)
        return false;
    for (size_t i = 0; i < chunk->m->length; ++i) {
        mc_world_chunk_entity_list *list = chunk->m->items[i];
        if (list == NULL)
            continue;
        for (size_t j = 0; j < list->count; ++j)
            if (list->items[j] == entity)
                return true;
    }
    return false;
}

static void bow_arrow_json(bow_json *json, mc_entity *entity, const fixture *f) {
    mc_arrow_state arrow;
    if (!mc_arrow_inspect(entity, &arrow)) {
        json->good = false;
        return;
    }
    const mc_arrow_fields *v = &arrow.fields;
    bj_put(
        json,
        "{\"class\":\"sl\",\"world\":%s,\"arrow\":{\"a\":%s,\"b\":%d,\"c\":%s,"
        "\"d\":%d,\"e\":%d,\"f\":%d,\"g\":%d,\"h\":%d,\"i\":%s,\"j\":%d,\"k\":%d},\"position\":[",
        entity->base.world == f->world ? "\"world-a\"" : "null", bz(v->a), v->b,
        v->c == f->player ? "\"shooter\"" : "null", v->d, v->e, v->f, v->g, v->h, bz(v->i), v->j,
        v->k);
    const double position[] = {entity->base.x, entity->base.y, entity->base.z};
    const double history[] = {entity->base.aJ, entity->base.aK, entity->base.aL,
                              entity->base.bl, entity->base.bm, entity->base.bn};
    const double bounds[] = {entity->bounds->min_x, entity->bounds->min_y, entity->bounds->min_z,
                             entity->bounds->max_x, entity->bounds->max_y, entity->bounds->max_z};
    const float dimensions[] = {entity->base.width, entity->base.height, entity->base.offset};
    for (size_t i = 0; i < 3; ++i)
        bj_put(json, "%s\"%016" PRIx64 "\"", i ? "," : "", bd(position[i]));
    bj_put(json, "],\"history\":[");
    for (size_t i = 0; i < 6; ++i)
        bj_put(json, "%s\"%016" PRIx64 "\"", i ? "," : "", bd(history[i]));
    bj_put(json, "],\"dimensions\":[");
    for (size_t i = 0; i < 3; ++i)
        bj_put(json, "%s\"%08" PRIx32 "\"", i ? "," : "", bf(dimensions[i]));
    bj_put(json, "],\"bounds\":[");
    for (size_t i = 0; i < 6; ++i)
        bj_put(json, "%s\"%016" PRIx64 "\"", i ? "," : "", bd(bounds[i]));
    bj_put(json, "],\"dead\":%s,\"watcher\":{\"map_null\":%s,\"dirty\":%s,\"records\":[",
           bz(entity->base.be), bz(entity->watcher == NULL || entity->watcher->map == NULL),
           bz(entity->watcher != NULL && entity->watcher->dirty));
    bool first_record = true;
    if (entity->watcher != NULL && entity->watcher->map != NULL)
        for (int key = 0; key < 32; ++key)
            for (const mc_entity_watch_node *node = entity->watcher->map->head; node;
                 node = node->next)
                if (node->key == key) {
                    const mc_entity_watch_record *r = node->record;
                    if (r == NULL || r->payload_kind != MC_ENTITY_WATCH_PAYLOAD_BYTE) {
                        json->good = false;
                        return;
                    }
                    bj_put(json,
                           "%s{\"key\":%d,\"type\":%d,\"id\":%d,\"value\":{\"kind\":\"Byte\","
                           "\"value\":%d},\"dirty\":%s}",
                           first_record ? "" : ",", key, r->type, r->index, (int)r->byte_value,
                           bz(r->dirty));
                    first_record = false;
                }
    bj_put(json, "]}}");
}

static bool bow_state_json(bow_json *json, const bow_observer *o) {
    bj_init(json);
    bj_put(json, "{\"main\":");
    bow_slots_json(json, o, o->inventory->main_slots, 36);
    bj_put(json, ",\"armor\":");
    bow_slots_json(json, o, o->inventory->armor_slots, 4);
    bj_put(json, ",\"selected\":%d,\"dirty\":%s,\"bow\":", o->inventory->selected,
           bz(o->inventory->changed));
    bow_stack_json(json, o->bow);
    bj_put(json, ",\"ammo_one\":");
    bow_stack_json(json, o->one);
    bj_put(json, ",\"ammo_two\":");
    bow_stack_json(json, o->two);
    bj_put(json, ",\"inventory_same\":%s,\"item_random\":",
           bz(o->f->player->local_player->fields.player.c == o->inventory));
    bow_random_json(json, o->item_random);
    bj_put(json, ",\"world_random\":");
    bow_random_json(json, o->f->world->fields.r);
    bj_put(json, ",\"player_random\":");
    bow_random_json(json, o->f->player->random);
    bj_put(json, ",\"remote\":%s,\"world_entities\":%zu,\"world_players\":%zu,\"sounds\":[",
           bz(o->f->world->fields.B), o->f->world->fields.b->count, o->f->world->fields.d->count);
    for (size_t i = 0; i < o->sound_count; ++i)
        bj_put(json, "%s%s", i ? "," : "", o->sounds[i].bytes);
    bj_put(json, "],\"publications\":[");
    for (size_t i = 0; i < o->publication_count; ++i)
        bj_put(json, "%s%s", i ? "," : "", o->publications[i].bytes);
    bj_put(json, "]}");
    return json->good;
}
