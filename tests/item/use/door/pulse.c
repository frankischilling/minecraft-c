/* Real controller press, indirect power and ordinary scheduled release.
 * Clock values are explicit inputs; the graphical scene owns live Timer proof. */
#define MC_PLAYER_STATISTICS_MAX_PROVIDER_CHUNKS 9
#define MC_DOOR_REFERENCE_ENTRY mc_pulse_included_door_reference_main
#include "reference.c"
#undef MC_DOOR_REFERENCE_ENTRY

#include "../../../../src/world/runtime/presence_internal.h"
#include "mc/client/controller/use.h"
#include "mc/world/schedule/membership.h"
#include "mc/world/schedule/ordered.h"

typedef struct pulse_event {
    int kind;
    int32_t xyz[6], tail[3];
    char name[32];
    const char *role;
    double position[3];
    float volume, pitch;
} pulse_event;

typedef struct pulse_fixture {
    door_fixture door;
    mc_client_singleplayer_controller *controller;
    pulse_event events[512];
    size_t count;
    bool invalid;
} pulse_fixture;

static pulse_event *pulse_event_begin(pulse_fixture *p, int kind, mc_world_runtime *world) {
    if (world != p->door.f->world || p->count == sizeof(p->events) / sizeof(*p->events)) {
        p->invalid = true;
        return NULL;
    }
    pulse_event *event = &p->events[p->count++];
    event->kind = kind;
    const int32_t xs[] = {10, 8, 8}, ys[] = {64, 64, 65};
    for (size_t i = 0; i < 3; ++i) {
        int32_t cell[2];
        door_read_cell(&p->door, xs[i], ys[i], 8, cell);
        event->tail[i] = cell[1];
    }
    return event;
}

static mc_world_storage_status pulse_cell(void *ctx, mc_world_runtime *world, int32_t x, int32_t y,
                                          int32_t z, mc_world_storage_error *cause,
                                          mc_world_access_failure *failure) {
    (void)cause;
    (void)failure;
    pulse_event *event = pulse_event_begin(ctx, 0, world);
    if (event == NULL)
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    event->xyz[0] = x;
    event->xyz[1] = y;
    event->xyz[2] = z;
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status pulse_range(void *ctx, mc_world_runtime *world, int32_t x0,
                                           int32_t y0, int32_t z0, int32_t x1, int32_t y1,
                                           int32_t z1, mc_world_storage_error *cause,
                                           mc_world_access_failure *failure) {
    (void)cause;
    (void)failure;
    pulse_event *event = pulse_event_begin(ctx, 1, world);
    if (event == NULL)
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    const int32_t xyz[] = {x0, y0, z0, x1, y1, z1};
    memcpy(event->xyz, xyz, sizeof(xyz));
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status pulse_sound(void *ctx, mc_world_runtime *world,
                                           const mc_registry_string *name, double x, double y,
                                           double z, float volume, float pitch,
                                           mc_world_storage_error *cause,
                                           mc_world_access_failure *failure) {
    (void)cause;
    (void)failure;
    pulse_fixture *p = ctx;
    pulse_event *event = pulse_event_begin(p, 2, world);
    mc_registry_string_view view;
    if (event == NULL || !mc_registry_string_read(name, &view) ||
        view.length >= sizeof(event->name)) {
        p->invalid = true;
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < view.length; ++i) {
        if (view.units[i] > 127) {
            p->invalid = true;
            return MC_WORLD_STORAGE_INVALID_ARGUMENT;
        }
        event->name[i] = (char)view.units[i];
    }
    event->name[view.length] = 0;
    event->position[0] = x;
    event->position[1] = y;
    event->position[2] = z;
    event->volume = volume;
    event->pitch = pitch;
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status pulse_level(void *ctx, mc_world_runtime *world, mc_entity *player,
                                           int32_t effect, int32_t x, int32_t y, int32_t z,
                                           int32_t data, mc_world_storage_error *cause,
                                           mc_world_access_failure *failure) {
    (void)cause;
    (void)failure;
    pulse_fixture *p = ctx;
    pulse_event *event = pulse_event_begin(p, 3, world);
    if (event == NULL)
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    const int32_t values[] = {effect, x, y, z, data, 0};
    memcpy(event->xyz, values, sizeof(values));
    event->role = player == NULL ? "null" : player == p->door.f->player ? "same" : "other";
    return MC_WORLD_STORAGE_OK;
}

static bool pulse_prepare(pulse_fixture *p, const char *resources) {
    door_fixture *d = &p->door;
    CHECK(door_create(d, resources, "pulse") && door_reset(d, 1, 1, 0));
    const mc_chunk_acquire_context *acquisition = mc_world_runtime_acquisition(d->f->world);
    for (int32_t x = -1; x <= 1; ++x)
        for (int32_t z = -1; z <= 1; ++z) {
            if (x == 0 && z == 0)
                continue;
            uint8_t *blocks = calloc(MC_CHUNK_BLOCKS, 1);
            mc_world_chunk *chunk = NULL;
            CHECK(blocks != NULL &&
                  mc_world_store_create_generated(d->f->store, d->f->world, 0, x, z, &blocks,
                                                  MC_CHUNK_BLOCKS, &chunk,
                                                  NULL) == MC_WORLD_STORAGE_OK &&
                  blocks == NULL &&
                  mc_chunk_cache_publish(acquisition->cache, x, z, mc_world_chunk_state(chunk)));
        }
    const mc_item_use_context context = {.math = d->math,
                                         .world_code_classes = d->f->app.world_classes};
    mc_item_use_state state;
    CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, d->stack, d->f->player, d->f->world,
                                 8, 63, 8, 1, &context, &d->call, NULL) == MC_ITEM_USE_OK &&
          mc_item_use_inspect(d->call, &state) && state.returned && state.result &&
          state.count_after == 0 && door_close_call(d) && door_remove_observer(d));
    mc_world_mutation_error *error = malloc(sizeof(*error));
    bool changed = false;
    CHECK(error != NULL);
    mc_world_mutation_error_init(error);
    CHECK(mc_world_runtime_block_metadata_set(d->f->world, 9, 64, 8, 5, 0, &changed, error) ==
              MC_WORLD_STORAGE_OK &&
          changed);
    mc_world_mutation_error_init(error);
    CHECK(mc_world_runtime_block_metadata_set(d->f->world, 10, 64, 8, 77, 1, &changed, error) ==
              MC_WORLD_STORAGE_OK &&
          changed);
    free(error);
    CHECK(mc_inventory_player_source_set(d->inventory, 0, NULL, NULL) == MC_INVENTORY_OK &&
          mc_client_singleplayer_controller_allocate(d->f->app.entities, d->f->app.profile, 0,
                                                     &p->controller,
                                                     NULL) == MC_SINGLEPLAYER_CONTROLLER_OK &&
          mc_client_singleplayer_controller_construct(p->controller, &d->f->app, NULL) ==
              MC_SINGLEPLAYER_CONTROLLER_OK &&
          mc_world_info_time_set(d->f->world->fields.x, 0) == MC_WORLD_INFO_OK);
    mc_java_random_reseed(d->f->world->fields.r, 2468);
    mc_java_random_reseed(d->f->player->random, 38);
    mc_java_random_reseed(d->item_random, 37);
    const mc_world_access_source_callbacks callbacks = {
        .cell = pulse_cell, .range = pulse_range, .sound = pulse_sound, .auxiliary = pulse_level};
    CHECK(mc_world_access_source_create(&callbacks, p, &d->access, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(d->f->world, d->access, NULL) == MC_WORLD_STORAGE_OK);
    return true;
}

static uint64_t pulse_double_bits(double value) {
    uint64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static uint32_t pulse_float_bits(float value) {
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static bool pulse_state(pulse_fixture *p, door_json *json) {
    door_fixture *d = &p->door;
    json->good = true;
    json->length = 0;
    json->bytes[0] = 0;
    int64_t time;
    bool loaded;
    mc_world_presence_error presence = {0};
    CHECK(mc_world_info_time_get(d->f->world->fields.x, &time) == MC_WORLD_INFO_OK &&
          mc_world_runtime_call_enter(d->f->world, NULL) == MC_WORLD_STORAGE_OK);
    const mc_world_storage_status present =
        mc_world_runtime_region_present_held(d->f->world, 2, 56, 0, 18, 72, 16, &loaded, &presence);
    mc_world_runtime_call_leave(d->f->world);
    CHECK(present == MC_WORLD_STORAGE_OK && loaded);
    dj_put(json, "{\"time\":%" PRId64 ",\"loaded\":%s,\"cells\":[", time, dj_bool(loaded));
    const int32_t xs[] = {8, 8, 8, 9, 10}, ys[] = {63, 64, 65, 64, 64};
    for (size_t i = 0; i < 5; ++i) {
        int32_t cell[2];
        door_read_cell(d, xs[i], ys[i], 8, cell);
        dj_put(json, "%s[%d,%d,8,%d,%d]", i == 0 ? "" : ",", xs[i], ys[i], cell[0], cell[1]);
    }
    const mc_scheduled_tick *entries[8];
    size_t count = 0;
    int32_t membership;
    CHECK(mc_scheduled_ordered_snapshot(d->f->world->fields.E, entries, 8, &count) ==
              MC_SCHEDULED_ORDERED_OK &&
          mc_scheduled_membership_size(d->f->world->fields.F, &membership) ==
              MC_SCHEDULED_MEMBERSHIP_OK);
    dj_put(json, "],\"scheduled\":[");
    for (size_t i = 0; i < count; ++i) {
        mc_scheduled_tick_fields fields;
        CHECK(mc_scheduled_tick_fields_get(entries[i], &fields) == MC_SCHEDULED_TICK_OK);
        dj_put(json, "%s[%d,%d,%d,%d,%" PRId64 "]", i == 0 ? "" : ",", fields.x, fields.y, fields.z,
               fields.block, fields.due_time);
    }
    dj_put(json, "],\"membership\":%d,\"world_random\":", membership);
    door_random_json(json, d->f->world->fields.r);
    dj_put(json, ",\"player_random\":");
    door_random_json(json, d->f->player->random);
    dj_put(json, ",\"item_random\":");
    door_random_json(json, d->item_random);
    dj_put(json, ",\"editing\":%s,\"remote\":%s,\"selected_empty\":%s,\"events\":[",
           dj_bool(d->f->world->fields.o), dj_bool(d->f->world->fields.B),
           dj_bool(d->inventory->main_slots[d->inventory->selected] == NULL));
    static const char *const names[] = {"cell", "range", "sound", "level"};
    for (size_t i = 0; i < p->count; ++i) {
        const pulse_event *e = &p->events[i];
        dj_put(json, "%s[\"%s\"", i == 0 ? "" : ",", names[e->kind]);
        if (e->kind == 2)
            dj_put(json,
                   ",\"%s\",\"%016" PRIx64 "\",\"%016" PRIx64 "\",\"%016" PRIx64 "\",\"%08" PRIx32
                   "\",\"%08" PRIx32 "\"",
                   e->name, pulse_double_bits(e->position[0]), pulse_double_bits(e->position[1]),
                   pulse_double_bits(e->position[2]), pulse_float_bits(e->volume),
                   pulse_float_bits(e->pitch));
        else {
            if (e->kind == 3)
                dj_put(json, ",\"%s\"", e->role);
            for (size_t j = 0; j < (e->kind == 0 ? 3u : e->kind == 1 ? 6u : 5u); ++j)
                dj_put(json, ",%d", e->xyz[j]);
        }
        dj_put(json, ",%d,%d,%d]", e->tail[0], e->tail[1], e->tail[2]);
    }
    dj_put(json, "]}");
    CHECK(json->good && !p->invalid);
    return true;
}

static bool pulse_run(pulse_fixture *p) {
    door_fixture *d = &p->door;
    door_json *before = malloc(sizeof(*before)), *after = malloc(sizeof(*after));
    mc_world_scheduled_drain_error *drain = calloc(1, sizeof(*drain));
    CHECK(before != NULL && after != NULL && drain != NULL);
    static const char *const operations[] = {"press",   "repeat", "drain0",  "time19",
                                             "drain19", "time20", "drain20", "drain20_again"};
    for (size_t step = 0; step < 8; ++step) {
        CHECK(pulse_state(p, before));
        bool result = false, has_result = true;
        unsigned int pc = 0;
        if (step < 2) {
            mc_singleplayer_use_call *call = NULL;
            const mc_singleplayer_use_context sources = {
                .math = d->math, .world_code_classes = d->f->app.world_classes};
            mc_singleplayer_use_state state;
            CHECK(mc_client_singleplayer_use_on_block_with_sources_begin(
                      p->controller, d->f->player, d->f->world, NULL, 10, 64, 8, 5, &sources, &call,
                      NULL) == MC_SINGLEPLAYER_USE_OK &&
                  mc_client_singleplayer_use_inspect(call, &state) && state.returned &&
                  state.result && state.activated && !state.item_entered &&
                  mc_client_singleplayer_use_retire(&call, NULL) == MC_SINGLEPLAYER_USE_OK);
            result = state.result;
            pc = state.source_pc;
        } else if (step == 3 || step == 5) {
            has_result = false;
            CHECK(mc_world_info_time_set(d->f->world->fields.x, step == 3 ? 19 : 20) ==
                  MC_WORLD_INFO_OK);
        } else {
            memset(drain, 0, sizeof(*drain));
            CHECK(mc_world_runtime_drain_scheduled(d->f->world, false, &result, drain) ==
                  MC_WORLD_STORAGE_OK);
            pc = drain->call.bytecode;
        }
        CHECK(pulse_state(p, after));
        printf("IRON_DOOR_PULSE_NATIVE {\"step\":%zu,\"operation\":\"%s\",\"returned\":true,"
               "\"result\":%s,\"exception\":\"NONE\",\"pc\":%u,\"before\":%s,\"after\":%s}\n",
               step, operations[step], has_result ? dj_bool(result) : "null", pc, before->bytes,
               after->bytes);
        CHECK(fflush(stdout) == 0);
    }
    CHECK(door_cell_is(d, 64, 71, 1) && door_cell_is(d, 65, 71, 9));
    int32_t button[2], ordered, membership;
    door_read_cell(d, 10, 64, 8, button);
    CHECK(button[0] == 77 && button[1] == 1 &&
          mc_scheduled_ordered_size(d->f->world->fields.E, &ordered) == MC_SCHEDULED_ORDERED_OK &&
          mc_scheduled_membership_size(d->f->world->fields.F, &membership) ==
              MC_SCHEDULED_MEMBERSHIP_OK &&
          ordered == 0 && membership == 0);
    free(before);
    free(after);
    free(drain);
    return true;
}

int main(int argc, char **argv) {
    if (argc != 5 || strcmp(argv[4], "pulse") != 0 || CD(argv[2]) != 0 || !mc_math_trig_init(&trig))
        return 2;
    FILE *profiles = fopen(argv[3], "rb");
    if (profiles == NULL)
        return 2;
    const int first = fgetc(profiles), second = fgetc(profiles), end = fgetc(profiles);
    if (fclose(profiles) != 0 || first != '0' || second != '\n' || end != EOF)
        return 2;
    pulse_fixture *p = calloc(1, sizeof(*p));
    if (p == NULL || !pulse_prepare(p, argv[1]) || !pulse_run(p) ||
        mc_client_singleplayer_controller_free(&p->controller, NULL) !=
            MC_SINGLEPLAYER_CONTROLLER_OK ||
        !door_destroy(&p->door))
        return 1;
    free(p);
    printf("Iron Door pulse: %zu checks; 8 operations; actual controller and scheduled drain\n",
           checks);
    return 0;
}
