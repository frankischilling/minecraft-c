typedef struct door_json {
    char bytes[262144];
    size_t length;
    bool good;
} door_json;

static void dj_put(door_json *json, const char *format, ...) {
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

static const char *dj_bool(bool value) {
    return value ? "true" : "false";
}

static uint64_t door_fnv(const uint8_t *bytes, size_t length) {
    uint64_t hash = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < length; ++i) {
        hash ^= bytes[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static void door_random_json(door_json *json, const mc_java_random *random) {
    if (random == NULL) {
        dj_put(json, "null");
        return;
    }
    uint64_t gaussian;
    memcpy(&gaussian, &random->next_next_gaussian, sizeof(gaussian));
    dj_put(json, "[\"%016" PRIx64 "\",%s,\"%016" PRIx64 "\"]", random->state,
           dj_bool(random->have_next_next_gaussian), gaussian);
}

static bool door_state_json(door_fixture *d, door_json *json) {
    json->length = 0;
    json->good = true;
    json->bytes[0] = 0;
    dj_put(json, "{\"cells\":[");
    bool comma = false;
    for (int32_t x = 7; x <= 9; ++x)
        for (int32_t z = 7; z <= 9; ++z)
            for (int32_t dy = -1; dy <= (d->activation_mode && x == 8 && z == 8 ? 12 : 1); ++dy) {
                const int32_t y = mc_java_i32_add(d->y, dy);
                int32_t cell[2];
                door_read_cell(d, x, y, z, cell);
                dj_put(json, "%s[%d,%d,%d,%d,%d]", comma ? "," : "", x, y, z, cell[0], cell[1]);
                comma = true;
            }
    const mc_chunk_data *data = d->chunk->data;
    dj_put(json,
           "],\"planes\":{\"blocks\":\"%016" PRIx64 "\",\"metadata\":\"%016" PRIx64
           "\",\"skylight\":\"%016" PRIx64 "\",\"block_light\":\"%016" PRIx64
           "\",\"heightmap\":\"%016" PRIx64 "\"},\"editing\":%s,\"remote\":%s,",
           door_fnv(data->blocks, MC_CHUNK_BLOCKS), door_fnv(data->metadata, MC_CHUNK_NIBBLE_BYTES),
           door_fnv(data->skylight, MC_CHUNK_NIBBLE_BYTES),
           door_fnv(data->block_light, MC_CHUNK_NIBBLE_BYTES),
           door_fnv(data->heightmap, MC_CHUNK_HEIGHTMAP_BYTES), dj_bool(d->f->world->fields.o),
           dj_bool(d->f->world->fields.B));
    mc_item_stack_fields stack;
    CHECK(mc_item_stack_fields_get(d->stack, &stack) == MC_ITEM_STACK_OK);
    dj_put(json,
           "\"stack\":{\"id\":%d,\"count\":%d,\"animation\":%d,\"damage\":%d},"
           "\"inventory_same\":%s,\"slot_same\":%s,\"world_random\":",
           stack.id, stack.count, stack.animation, stack.damage,
           dj_bool(d->f->player->local_player->fields.player.c == d->inventory),
           dj_bool(d->inventory->main_slots[0] == d->stack));
    door_random_json(json, d->f->world->fields.r);
    dj_put(json, ",\"player_random\":");
    door_random_json(json, d->f->player->random);
    dj_put(json, ",\"item_random\":");
    door_random_json(json, d->item_random);
    int32_t wood, iron;
    CHECK(mc_client_stats_writer_value(d->f->app.stats_writer_retained,
                                       d->f->app.registry->statistics.E[324], &wood,
                                       NULL) == MC_CLIENT_STATS_OK &&
          mc_client_stats_writer_value(d->f->app.stats_writer_retained,
                                       d->f->app.registry->statistics.E[330], &iron,
                                       NULL) == MC_CLIENT_STATS_OK);
    dj_put(json, ",\"statistics\":{\"used_wood\":%d,\"used_iron\":%d},\"events\":[", wood, iron);
    for (size_t i = 0; i < d->event_count; ++i) {
        const door_event *event = &d->events[i];
        if (event->level) {
            dj_put(json, "%s[\"level\",\"%s\",%d,%d,%d,%d,%d]", i == 0 ? "" : ",", event->role,
                   event->xyz[0], event->xyz[1], event->xyz[2], event->xyz[3], event->xyz[4]);
            continue;
        }
        dj_put(json, "%s[\"%s\"", i == 0 ? "" : ",", event->range ? "range" : "cell");
        for (size_t j = 0; j < (event->range ? 6u : 3u); ++j)
            dj_put(json, ",%d", event->xyz[j]);
        for (size_t j = 0; j < 4; ++j)
            dj_put(json, ",%d", event->halves[j]);
        dj_put(json, ",%s,%d]", dj_bool(event->editing), event->count);
    }
    dj_put(json, "]}");
    CHECK(json->good);
    return true;
}
