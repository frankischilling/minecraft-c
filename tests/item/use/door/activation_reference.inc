static bool door_activation_profile(const char *resources, const int32_t n[12], size_t *calls) {
    CHECK(n[1] >= 0 && n[1] <= 1 && n[2] >= 0 && n[2] <= 1 && n[4] >= 0 && n[4] <= 10 &&
          n[5] >= 0 && n[5] <= 2 && n[6] >= 0 && n[6] <= 1 && n[7] >= 0 && n[7] <= 1 && n[8] >= 0 &&
          n[8] <= 1 && (n[9] == 0 || (n[9] >= 3 && n[9] <= 5)) && n[10] >= 1 && n[10] <= 2 &&
          n[11] >= 1 && n[11] <= 10);
    door_fixture *d = calloc(1, sizeof(*d));
    door_json *before = malloc(sizeof(*before)), *after = malloc(sizeof(*after));
    char directory[48];
    CHECK(d != NULL && before != NULL && after != NULL &&
          snprintf(directory, sizeof(directory), "activation%d", n[0]) > 0 &&
          door_create(d, resources, directory) && door_reset(d, n[2], 1, 0));
    d->activation_mode = true;
    d->fault = n[9];
    d->f->world->fields.B = n[6] != 0;
    const int32_t id = n[2] == 0 ? 64 : 71;
    if (n[5] != 2)
        door_put(d, 8, 64, 8, id, n[3]);
    if (n[5] != 1)
        for (int32_t offset = 1; offset <= n[11]; ++offset)
            door_put(d, 8, 64 + offset, 8, id, mc_java_i32_add(n[3], 8));
    const mc_block *block = NULL;
    CHECK(mc_registry_block_static_get(d->f->app.registry, n[2] == 0 ? "aF" : "aM", &block, NULL) ==
              MC_REGISTRY_OK &&
          block != NULL);
    for (int32_t step = 0; step < n[10]; ++step) {
        CHECK(door_state_json(d, before));
        mc_world_placement_error error = {0};
        bool value = false;
        d->activation_error = &error;
        mc_world_runtime *const world = n[7] ? NULL : d->f->world;
        mc_entity *const player = n[8] ? NULL : d->f->player;
        const mc_world_storage_status status =
            n[1] == 0 ? mc_world_block_activate(d->f->app.registry, block, world, 8, 64 + n[4], 8,
                                                player, &value, &error)
                      : mc_world_block_clicked(d->f->app.registry, block, world, 8, 64 + n[4], 8,
                                               player, &error);
        CHECK(door_state_json(d, after));
        const bool returned = status == MC_WORLD_STORAGE_OK && error.returned;
        CHECK(returned || !error.source_exception || error.exception_class != NULL);
        printf("DOOR_ACT_NATIVE {\"case\":%d,\"step\":%d,\"returned\":%s,\"result\":%s,"
               "\"exception\":\"%s\",\"pc\":%u,\"before\":%s,\"after\":%s}\n",
               n[0], step, dj_bool(returned), returned && n[1] == 0 ? dj_bool(value) : "null",
               returned                 ? "NONE"
               : error.source_exception ? error.exception_class
                                        : "NATIVE",
               error.site.pc, before->bytes, after->bytes);
        CHECK(fflush(stdout) == 0);
        if (d->receipt != NULL)
            CHECK(mc_world_access_receipt_retire(&d->receipt, NULL) == MC_WORLD_STORAGE_BUSY);
        CHECK(mc_world_placement_error_retire(&error) && mc_world_placement_error_retire(&error) &&
              mc_world_access_receipt_retire(&d->receipt, NULL) == MC_WORLD_STORAGE_OK &&
              d->f->world->active_calls == 0 && d->f->world->local_leases == 0);
        d->activation_error = NULL;
        ++*calls;
    }
    CHECK(door_destroy(d));
    free(before);
    free(after);
    free(d);
    return true;
}
