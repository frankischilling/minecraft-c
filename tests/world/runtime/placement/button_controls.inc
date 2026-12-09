/* Authored wall masks in source order: west, east, north, south. */
static bool button_placement(fixture *f) {
    bool ok = false, registered = false;
    mc_world_runtime *world = f->worlds[2];
    const mc_block *button = f->registry[0]->blocks.m[77];
    mc_world_placement_error e = {0};
    mc_world_access *access = NULL;
    button_observer observer = {0};
    const mc_world_access_callbacks callbacks = {
        .cell = button_observe_cell, .range = button_observe_range, .sound = button_observe_sound};
    const int32_t xs[] = {11, 13, 12, 12};
    const int32_t zs[] = {8, 8, 7, 9};
    CHECK(mc_world_access_create(&callbacks, &observer, &access, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(world, access, NULL) == MC_WORLD_STORAGE_OK);
    registered = true;
    CHECK(button_set(world, 12, 63, 8, 1, 0));
    for (unsigned int mask = 0; mask < 16; ++mask) {
        int32_t fallback = 0;
        for (unsigned int i = 0; i < 4; ++i) {
            CHECK(button_set(world, xs[i], 64, zs[i], (mask & (1u << i)) ? 1 : 0, 0));
            if (fallback == 0 && (mask & (1u << i)) != 0)
                fallback = (int32_t)i + 1;
        }
        if (fallback == 0)
            fallback = 1;
        for (int32_t face = 0; face < 6; ++face) {
            const bool supported = face >= 2 && (mask & (1u << (5 - face))) != 0;
            const int32_t orientation = supported ? 6 - face : fallback;
            for (int32_t powered = 0; powered <= 8; powered += 8) {
                CHECK(button_set(world, 12, 64, 8, 77, powered));
                const mc_java_random before = *world->fields.r;
                bool base = false, allowed = false;
                observer = (button_observer){.valid = true, .metadata = powered + orientation};
                CHECK(mc_world_block_can_place_base(f->registry[0], button, world, 12, 64, 8, &base,
                                                    &e) == MC_WORLD_STORAGE_OK &&
                      base == (mask != 0) && mc_world_placement_error_retire(&e));
                CHECK(mc_world_block_can_place(f->registry[0], button, world, 12, 64, 8, face,
                                               &allowed, &e) == MC_WORLD_STORAGE_OK &&
                      allowed == supported && mc_world_placement_error_retire(&e));
                CHECK(mc_world_block_placed_face(f->registry[0], button, world, 12, 64, 8, face,
                                                 &e) == MC_WORLD_STORAGE_OK &&
                      e.returned && e.site.pc == 148 && observer.valid &&
                      button_cell(world, 77, powered + orientation) &&
                      mc_world_placement_error_retire(&e));
                int32_t id = -1, metadata = -1;
                CHECK(mc_world_runtime_block_get(world, 12, 64, 8, &id, NULL) ==
                          MC_WORLD_STORAGE_OK &&
                      mc_world_runtime_metadata_get(world, 12, 64, 8, &metadata, NULL) ==
                          MC_WORLD_STORAGE_OK);
                CHECK(
                    printf("BUTTON {\"kind\":\"placement\",\"mask\":%u,\"face\":%d,\"powered\":%d,"
                           "\"base\":%s,\"face_result\":%s,\"id\":%d,\"metadata\":%d,"
                           "\"event_order\":\"%.*s\",\"world_random_unchanged\":%s}\n",
                           mask, face, powered, base ? "true" : "false", allowed ? "true" : "false",
                           id, metadata, (int)observer.count, observer.events,
                           button_random_equal(&before, world->fields.r) ? "true" : "false") > 0);
            }
        }
    }
    ok = true;
cleanup:
    (void)mc_world_placement_error_retire(&e);
    if (registered) {
        bool removed = false;
        if (mc_world_runtime_remove_world_access(world, access, &removed, NULL) !=
                MC_WORLD_STORAGE_OK ||
            !removed)
            ok = false;
    }
    if (mc_world_access_free(access, NULL) != MC_WORLD_STORAGE_OK)
        ok = false;
    return ok;
}

static bool button_press(fixture *f, mc_world_runtime *world, const mc_block *button, bool click,
                         mc_world_placement_error *error) {
    bool value = false;
    if (click)
        return mc_world_block_clicked(f->registry[0], button, world, 12, 64, 8, NULL, error) ==
                   MC_WORLD_STORAGE_OK &&
               error->returned;
    return mc_world_block_activate(f->registry[0], button, world, 12, 64, 8, NULL, &value, error) ==
               MC_WORLD_STORAGE_OK &&
           value && error->returned;
}

static bool button_pulses(fixture *f) {
    bool ok = false, registered = false;
    mc_world_runtime *world = f->worlds[2];
    const mc_block *button = f->registry[0]->blocks.m[77];
    mc_world_placement_error e = {0};
    mc_world_scheduled_drain_error *drain = calloc(1, sizeof(*drain));
    mc_world_mutation_error *tick = calloc(1, sizeof(*tick));
    mc_world_access *access = NULL;
    button_observer observer = {0};
    const mc_world_access_callbacks callbacks = {
        .cell = button_observe_cell, .range = button_observe_range, .sound = button_observe_sound};
    const int32_t xs[] = {11, 13, 12, 12};
    const int32_t zs[] = {8, 8, 7, 9};
    CHECK(drain != NULL && tick != NULL);
    for (size_t i = 0; i < 4; ++i)
        CHECK(button_set(world, xs[i], 64, zs[i], 1, 0));
    CHECK(mc_world_access_create(&callbacks, &observer, &access, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(world, access, NULL) == MC_WORLD_STORAGE_OK);
    registered = true;
    for (int32_t orientation = 0; orientation < 8; ++orientation) {
        for (int32_t powered = 0; powered <= 8; powered += 8) {
            for (int32_t mode = 0; mode < 2; ++mode) {
                CHECK(button_set(world, 12, 64, 8, 77, orientation | powered) &&
                      plate_counts(world, 0, 0));
                CHECK(mc_world_info_time_set(world->fields.x, 0) == MC_WORLD_INFO_OK);
                observer = (button_observer){.valid = true, .metadata = orientation | 8};
                const mc_java_random before = *world->fields.r;
                CHECK(button_press(f, world, button, mode != 0, &e));
                CHECK((e.schedule != NULL) == (powered == 0) &&
                      mc_world_placement_error_retire(&e) && observer.valid &&
                      button_cell(world, 77, orientation | 8));
                int32_t queued = -1, pressed = -1;
                CHECK(mc_scheduled_ordered_size(world->fields.E, &queued) ==
                          MC_SCHEDULED_ORDERED_OK &&
                      mc_world_runtime_metadata_get(world, 12, 64, 8, &pressed, NULL) ==
                          MC_WORLD_STORAGE_OK);
                int64_t due = 0;
                if (queued != 0) {
                    mc_scheduled_tick *record = NULL;
                    mc_scheduled_tick_fields fields;
                    CHECK(mc_scheduled_ordered_first(world->fields.E, &record) ==
                          MC_SCHEDULED_ORDERED_OK);
                    const mc_scheduled_tick_status status =
                        mc_scheduled_tick_fields_get(record, &fields);
                    mc_scheduled_tick_release(record);
                    CHECK(status == MC_SCHEDULED_TICK_OK && fields.block == 77);
                    due = fields.due_time;
                }
                char press_events[sizeof(observer.events)];
                const size_t press_count = observer.count;
                memcpy(press_events, observer.events, press_count);
                observer.count = 0;
                CHECK(button_press(f, world, button, mode != 0, &e) && e.schedule == NULL &&
                      mc_world_placement_error_retire(&e) && observer.count == 0);
                int32_t repeated = -1, repeat_queue = -1;
                CHECK(mc_scheduled_ordered_size(world->fields.E, &repeat_queue) ==
                          MC_SCHEDULED_ORDERED_OK &&
                      mc_world_runtime_metadata_get(world, 12, 64, 8, &repeated, NULL) ==
                          MC_WORLD_STORAGE_OK);
                bool early = false, before_due = false, after_due = true;
                CHECK(mc_world_runtime_drain_scheduled(world, false, &early, drain) ==
                      MC_WORLD_STORAGE_OK);
                CHECK(mc_world_info_time_set(world->fields.x, 19) == MC_WORLD_INFO_OK &&
                      mc_world_runtime_drain_scheduled(world, false, &before_due, drain) ==
                          MC_WORLD_STORAGE_OK &&
                      early == (queued != 0) && before_due == (queued != 0) &&
                      observer.count == 0 && button_cell(world, 77, orientation | 8));
                int32_t before_due_metadata = -1;
                CHECK(mc_world_runtime_metadata_get(world, 12, 64, 8, &before_due_metadata, NULL) ==
                      MC_WORLD_STORAGE_OK);
                observer.metadata = orientation;
                CHECK(mc_world_info_time_set(world->fields.x, 20) == MC_WORLD_INFO_OK &&
                      mc_world_runtime_drain_scheduled(world, false, &after_due, drain) ==
                          MC_WORLD_STORAGE_OK &&
                      !after_due && plate_counts(world, 0, 0));
                if (queued == 0) {
                    CHECK(mc_world_runtime_call_enter(world, NULL) == MC_WORLD_STORAGE_OK);
                    mc_world_mutation_error_init(tick);
                    const bool completed =
                        mc_world_mutation_block_tick(world, button, 12, 64, 8, NULL, tick);
                    mc_world_runtime_call_leave(world);
                    CHECK(completed);
                }
                int32_t released = -1, final_queue = -1, membership = -1;
                CHECK(observer.valid && button_cell(world, 77, orientation) &&
                      mc_world_runtime_metadata_get(world, 12, 64, 8, &released, NULL) ==
                          MC_WORLD_STORAGE_OK &&
                      mc_scheduled_ordered_size(world->fields.E, &final_queue) ==
                          MC_SCHEDULED_ORDERED_OK &&
                      mc_scheduled_membership_size(world->fields.F, &membership) ==
                          MC_SCHEDULED_MEMBERSHIP_OK);
                char due_text[32];
                if (queued == 0)
                    CHECK(snprintf(due_text, sizeof(due_text), "null") > 0);
                else
                    CHECK(snprintf(due_text, sizeof(due_text), "%lld", (long long)due) > 0);
                CHECK(printf(
                          "BUTTON "
                          "{\"kind\":\"activation\",\"orientation\":%d,\"powered\":%d,\"click\":%s,"
                          "\"pressed\":%d,\"press_order\":\"%.*s\",\"queued\":%d,\"due\":%s,"
                          "\"repeat\":%d,\"repeat_queue\":%d,\"repeat_order\":\"\",\"early_"
                          "pending\":%s,"
                          "\"before_due_pending\":%s,\"before_due_metadata\":%d,\"after_due_"
                          "pending\":%s,"
                          "\"released\":%d,\"release_order\":\"%.*s\",\"final_queue\":%d,"
                          "\"membership\":%d,"
                          "\"world_random_unchanged\":%s}\n",
                          orientation, powered, mode != 0 ? "true" : "false", pressed,
                          (int)press_count, press_events, queued, due_text, repeated, repeat_queue,
                          early ? "true" : "false", before_due ? "true" : "false",
                          before_due_metadata, after_due ? "true" : "false", released,
                          (int)observer.count, observer.events, final_queue, membership,
                          button_random_equal(&before, world->fields.r) ? "true" : "false") > 0);
            }
        }
    }
    ok = true;
cleanup:
    (void)mc_world_placement_error_retire(&e);
    if (registered) {
        bool removed = false;
        if (mc_world_runtime_remove_world_access(world, access, &removed, NULL) !=
                MC_WORLD_STORAGE_OK ||
            !removed)
            ok = false;
    }
    if (mc_world_access_free(access, NULL) != MC_WORLD_STORAGE_OK)
        ok = false;
    free(tick);
    free(drain);
    return ok;
}
