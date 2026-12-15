/* Reuse real Store/Registry/Entity construction and checked retirement.
 * The included fixture main is renamed and never run. */
#define MC_PRESSURE_MAIN_NAME mc_button_pressure_fixture_main
#include "test_pressure_plate.c"
#undef MC_PRESSURE_MAIN_NAME

#include "../../../src/core/math/execution_internal.h"
#include "../../../src/world/runtime/mutation/button/button_internal.h"
#include "mc/world/runtime/placement.h"

static bool button_random_equal(const mc_java_random *left, const mc_java_random *right) {
    return left->state == right->state &&
           left->have_next_next_gaussian == right->have_next_next_gaussian &&
           memcmp(&left->next_next_gaussian, &right->next_next_gaussian, sizeof(double)) == 0;
}

static bool button_cell(mc_world_runtime *world, int32_t id, int32_t metadata) {
    int32_t actual_id = -1, actual_metadata = -1;
    return mc_world_runtime_block_get(world, 12, 64, 8, &actual_id, NULL) == MC_WORLD_STORAGE_OK &&
           mc_world_runtime_metadata_get(world, 12, 64, 8, &actual_metadata, NULL) ==
               MC_WORLD_STORAGE_OK &&
           actual_id == id && actual_metadata == metadata;
}

static bool button_set(mc_world_runtime *world, int32_t x, int32_t y, int32_t z, int32_t id,
                       int32_t metadata) {
    /* Authored inputs match the original collector's direct Chunk arrays.
     * Notifying setters remain the operations under test after preparation. */
    mc_chunk_state *chunk = NULL;
    if (y < 0 || y >= 128 ||
        mc_world_runtime_get(world, x >> 4, z >> 4, &chunk) != MC_CHUNK_ACQUIRE_OK ||
        chunk == NULL || chunk->data == NULL)
        return false;
    const size_t index = (((size_t)x & 15u) << 11) | (((size_t)z & 15u) << 7) | (size_t)y;
    const unsigned int shift = (unsigned int)(index & 1u) * 4u;
    chunk->data->blocks[index] = (uint8_t)id;
    chunk->data->metadata[index >> 1] =
        (uint8_t)(((unsigned int)chunk->data->metadata[index >> 1] & ~(15u << shift)) |
                  (((uint32_t)metadata & 15u) << shift));
    return true;
}

static bool button_call(mc_world_runtime *world, const mc_block *block, bool removed,
                        mc_world_mutation_error *error) {
    if (mc_world_runtime_call_enter(world, NULL) != MC_WORLD_STORAGE_OK)
        return false;
    mc_world_mutation_error_init(error);
    const bool completed =
        removed ? mc_world_mutation_block_removed(world, block, 12, 64, 8, error)
                : mc_world_mutation_block_neighbor(world, block, 12, 64, 8, 923, error);
    mc_world_runtime_call_leave(world);
    return completed;
}

static bool button_support_masks(fixture *f) {
    bool ok = false;
    mc_world_runtime *world = f->worlds[0];
    const mc_block *button = f->registry[0]->blocks.m[77];
    mc_world_mutation_error *error = calloc(1, sizeof(*error));
    const int32_t xs[] = {11, 13, 12, 12};
    const int32_t zs[] = {8, 8, 7, 9};
    CHECK(error != NULL && button != NULL && button->kind == MC_BLOCK_BUTTON &&
          f->registry[0]->blocks.n[77]);
    for (unsigned int mask = 0; mask < 16; ++mask) {
        CHECK(button_set(world, 12, 64, 8, 0, 0));
        for (size_t i = 0; i < 4; ++i)
            CHECK(button_set(world, xs[i], 64, zs[i], (mask & (1u << i)) != 0 ? 1 : 0, 0));
        for (int32_t metadata = 0; metadata < 16; ++metadata) {
            const int32_t orientation = metadata & 7;
            const bool matched = orientation >= 1 && orientation <= 4;
            const bool survives =
                mask != 0 && (!matched || (mask & (1u << (unsigned int)(orientation - 1))) != 0);
            CHECK(button_set(world, 12, 64, 8, 77, metadata));
            const mc_java_random before = *world->fields.r;
            /* Remote affects inherited Item dropping and notifications. It is
             * deliberately not a guard in the Button neighbor body. */
            world->fields.B = true;
            const bool completed = button_call(world, button, false, error);
            world->fields.B = false;
            CHECK(completed && error->hook_class == NULL && error->hook_method == NULL &&
                  button_cell(world, survives ? 77 : 0, survives ? metadata : 0) &&
                  world->fields.b->count == 0 && world->active_calls == 0 &&
                  world->local_leases == 0);
            int32_t id_after = -1, metadata_after = -1;
            CHECK(mc_world_runtime_block_get(world, 12, 64, 8, &id_after, NULL) ==
                      MC_WORLD_STORAGE_OK &&
                  mc_world_runtime_metadata_get(world, 12, 64, 8, &metadata_after, NULL) ==
                      MC_WORLD_STORAGE_OK);
            CHECK(printf("BUTTON {\"kind\":\"neighbor\",\"mask\":%u,\"metadata\":%d,"
                         "\"id_after\":%d,\"metadata_after\":%d,\"world_random_unchanged\":%s}\n",
                         mask, metadata, id_after, metadata_after,
                         button_random_equal(&before, world->fields.r) ? "true" : "false") > 0);
        }
    }
    CHECK(button_set(world, 12, 64, 8, 0, 0));
    for (size_t i = 0; i < 4; ++i)
        CHECK(button_set(world, xs[i], 64, zs[i], 1, 0));
    for (int32_t metadata = 0; metadata < 16; ++metadata) {
        CHECK(button_set(world, 12, 64, 8, 77, metadata));
        CHECK(button_call(world, button, true, error) && button_cell(world, 77, metadata) &&
              error->hook_class == NULL && error->hook_method == NULL);
    }
    /* A missing actual provider fails at the first short-circuited support
     * query. The current neighbor and deepest predicate sites both survive. */
    mc_chunk_provider *const provider = world->fields.v;
    world->fields.v = NULL;
    const bool completed = button_call(world, button, false, error);
    world->fields.v = provider;
    CHECK(!completed && error->status != MC_WORLD_STORAGE_OK &&
          strcmp(error->hook_class, "oi") == 0 && strcmp(error->hook_method, "b(Lfd;IIII)V") == 0 &&
          error->hook_bytecode == 6 && strcmp(error->cause_hook_class, "oi") == 0 &&
          strcmp(error->cause_hook_method, "a(Lfd;III)Z") == 0 && error->cause_hook_bytecode == 7 &&
          world->active_calls == 0 && world->local_leases == 0);
    /* Actual support loss publishes one Button Item and clears the block. */
    CHECK(button_set(world, 13, 64, 8, 0, 0) && button_set(world, 12, 64, 7, 0, 0) &&
          button_set(world, 12, 64, 9, 0, 0) && button_set(world, 12, 64, 8, 77, 1));
    bool changed = false;
    CHECK(mc_world_runtime_block_set(world, 11, 64, 8, 0, &changed, error) == MC_WORLD_STORAGE_OK &&
          changed && button_cell(world, 0, 0) && world->fields.b->count == 1 &&
          world->active_calls == 0 && world->local_leases == 0);
    ok = true;
cleanup:
    if (world != NULL)
        world->fields.B = false;
    free(error);
    return ok;
}

typedef struct button_observer {
    char events[16];
    size_t count;
    bool fail_sound;
    bool valid;
    int32_t metadata;
} button_observer;

static mc_world_storage_status button_event(button_observer *o, mc_world_runtime *world, char event,
                                            mc_world_storage_error *error) {
    o->valid = o->valid && button_cell(world, 77, o->metadata) && o->count < sizeof(o->events);
    if (!o->valid) {
        *error = (mc_world_storage_error){MC_WORLD_STORAGE_INVALID_DATA,
                                          "Button release callback arguments/order", 0};
        return error->status;
    }
    o->events[o->count++] = event;
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status button_observe_cell(void *context, mc_world_runtime *world,
                                                   int32_t x, int32_t y, int32_t z,
                                                   mc_world_storage_error *error) {
    button_observer *o = context;
    o->valid = o->valid && x == 12 && y == 64 && z == 8;
    return button_event(o, world, 'C', error);
}

static mc_world_storage_status button_observe_range(void *context, mc_world_runtime *world,
                                                    int32_t x, int32_t y, int32_t z, int32_t max_x,
                                                    int32_t max_y, int32_t max_z,
                                                    mc_world_storage_error *error) {
    button_observer *o = context;
    o->valid = o->valid && x == 12 && y == 64 && z == 8 && max_x == x && max_y == y && max_z == z;
    return button_event(o, world, 'R', error);
}

static mc_world_storage_status button_observe_sound(void *context, mc_world_runtime *world,
                                                    const mc_registry_string *name, double x,
                                                    double y, double z, float volume, float pitch,
                                                    mc_world_storage_error *error) {
    button_observer *o = context;
    static const char click[] = "random.click";
    o->valid = o->valid && name != NULL && name->length == sizeof(click) - 1u && x == 12.5 &&
               y == 64.5 && z == 8.5 && volume == 0.3f &&
               pitch == ((o->metadata & 8) != 0 ? 0.6f : 0.5f);
    for (size_t i = 0; o->valid && i < sizeof(click) - 1u; ++i)
        o->valid = name->units[i] == (uint16_t)click[i];
    const mc_world_storage_status status = button_event(o, world, 'S', error);
    if (status == MC_WORLD_STORAGE_OK && o->fail_sound) {
        *error = (mc_world_storage_error){MC_WORLD_STORAGE_IO_ERROR,
                                          "Button release actual sound failure", 77};
        return error->status;
    }
    return status;
}

static bool button_releases(fixture *f) {
    bool ok = false, registered = false;
    mc_world_runtime *world = f->worlds[2];
    const mc_block *button = f->registry[0]->blocks.m[77];
    mc_world_mutation_error *error = calloc(1, sizeof(*error));
    mc_world_scheduled_drain_error *drain = calloc(1, sizeof(*drain));
    mc_world_access *access = NULL;
    button_observer observer = {0};
    const mc_world_access_callbacks callbacks = {
        .cell = button_observe_cell, .range = button_observe_range, .sound = button_observe_sound};
    CHECK(error != NULL && drain != NULL && button_set(world, 11, 64, 8, 1, 0) &&
          button_set(world, 13, 64, 8, 1, 0) && button_set(world, 12, 64, 7, 1, 0) &&
          button_set(world, 12, 64, 9, 1, 0));
    CHECK(mc_world_access_create(&callbacks, &observer, &access, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(world, access, NULL) == MC_WORLD_STORAGE_OK);
    registered = true;
    mc_registry_block_t_view flags;
    bool observes = false;
    CHECK(mc_registry_block_t_get(f->registry[0], &flags, NULL) == MC_REGISTRY_OK &&
          mc_registry_block_t_at(&flags, 77, &observes, NULL) == MC_REGISTRY_OK);
    for (int32_t orientation = 0; orientation < 8; ++orientation) {
        CHECK(button_set(world, 12, 64, 8, 77, orientation | 8));
        observer = (button_observer){.valid = true, .metadata = orientation};
        mc_world_schedule_error scheduled;
        CHECK(mc_world_runtime_schedule(world, 12, 64, 8, 77, 20, &scheduled) ==
                  MC_WORLD_STORAGE_OK &&
              plate_counts(world, 1, 1));
        bool pending = true;
        CHECK(mc_world_runtime_drain_scheduled(world, true, &pending, drain) ==
                  MC_WORLD_STORAGE_OK &&
              !pending && drain->iterations == 1 && drain->removed == 1 &&
              button_cell(world, 77, orientation) && plate_counts(world, 0, 0) && observer.valid &&
              observer.count == (observes ? 3u : 2u) &&
              memcmp(observer.events, observes ? "CSR" : "SR", observer.count) == 0 &&
              world->active_calls == 0 && world->local_leases == 0);
        observer.count = 0;
        CHECK(mc_world_runtime_call_enter(world, NULL) == MC_WORLD_STORAGE_OK);
        mc_world_mutation_error_init(error);
        const bool completed = mc_world_mutation_block_tick(world, button, 12, 64, 8, NULL, error);
        mc_world_runtime_call_leave(world);
        CHECK(completed && error->hook_class == NULL && observer.count == 0);
    }
    CHECK(button_set(world, 12, 64, 8, 77, 9));
    observer = (button_observer){.valid = true, .fail_sound = true, .metadata = 1};
    CHECK(mc_world_runtime_call_enter(world, NULL) == MC_WORLD_STORAGE_OK);
    mc_world_mutation_error_init(error);
    const bool sound_completed =
        mc_world_mutation_block_tick(world, button, 12, 64, 8, NULL, error);
    mc_world_runtime_call_leave(world);
    CHECK(!sound_completed && error->status == MC_WORLD_STORAGE_IO_ERROR &&
          error->cause.system_error == 77 && error->hook_bytecode == 191 &&
          strcmp(error->hook_class, "oi") == 0 && button_cell(world, 77, 1) && observer.valid &&
          observer.count == (observes ? 2u : 1u) &&
          memcmp(observer.events, observes ? "CS" : "S", observer.count) == 0);
    mc_chunk_provider *const provider = world->fields.v;
    world->fields.B = true;
    world->fields.v = NULL;
    CHECK(mc_world_runtime_call_enter(world, NULL) == MC_WORLD_STORAGE_OK);
    mc_world_mutation_error_init(error);
    const bool remote_completed =
        mc_world_mutation_block_tick(world, button, 12, 64, 8, NULL, error);
    mc_world_runtime_call_leave(world);
    world->fields.v = provider;
    world->fields.B = false;
    CHECK(remote_completed && error->hook_class == NULL && world->active_calls == 0 &&
          world->local_leases == 0);
    ok = true;
cleanup:
    if (world != NULL)
        world->fields.B = false;
    if (registered) {
        bool removed = false;
        if (mc_world_runtime_remove_world_access(world, access, &removed, NULL) !=
                MC_WORLD_STORAGE_OK ||
            !removed)
            ok = false;
    }
    if (mc_world_access_free(access, NULL) != MC_WORLD_STORAGE_OK)
        ok = false;
    free(drain);
    free(error);
    return ok;
}

#include "placement/button_controls.inc"

typedef struct button_execution_fixture {
    mc_entity_tick_execution execution;
    mc_math_execution math;
    mc_math_classes *math_owner;
    mc_world_runtime_execution_result result;
    mc_entity_tick_execution_world_token world;
    mc_world_mutation_execution_call *call;
    mc_world_mutation_error error;
    mc_world_storage_status raw;
} button_execution_fixture;

static bool button_owned_neighbors(fixture *f) {
    bool ok = false;
    button_execution_fixture *s = calloc(1, sizeof(*s));
    mc_world_runtime *world = f->worlds[4];
    static const mc_entity_tick_execution_site site = {"native.button", "run", "()V", 0};
    static const mc_world_runtime_execution_code code = {{"lm", "e", "()V", 6},
                                                         {"lm", "e", "()V", 33}};
    CHECK(s != NULL && mc_math_classes_create(SIZE_MAX, &s->math_owner, NULL) == MC_MATH_CLASS_OK);
    CHECK(button_set(world, 13, 64, 8, 1, 0) && button_set(world, 12, 64, 8, 77, 2));
    const size_t items = world->fields.b->count;
    for (unsigned int mode = 0; mode < 2; ++mode) {
        mc_math_execution_init(&s->math, s->math_owner);
        mc_entity_tick_execution_init(&s->execution, &s->math);
        mc_world_runtime_execution_result_init(&s->result);
        mc_world_mutation_error_init(&s->error);
        CHECK(mc_entity_tick_execution_push_world(&s->execution, world, site, &s->world) ==
              MC_WORLD_STORAGE_OK);
        const mc_world_mutation_execution_context context = {.execution = &s->execution,
                                                             .code_classes = f->classes[0],
                                                             .code = code,
                                                             .result = &s->result,
                                                             .world = s->world};
        s->raw = MC_WORLD_STORAGE_LIMIT;
        bool completed;
        if (mode == 0) {
            completed = mc_world_runtime_metadata_set_in_execution(&context, world, 13, 64, 8, 1,
                                                                   &s->call, &s->raw, &s->error);
        } else {
            bool changed = false;
            completed = mc_world_runtime_block_set_in_execution(
                &context, world, 13, 64, 8, 0, &changed, &s->call, &s->raw, &s->error);
            if (completed)
                CHECK(changed);
        }
        if (!completed || s->raw != MC_WORLD_STORAGE_OK ||
            s->result.ownership_status != MC_WORLD_STORAGE_OK || s->call != NULL)
            fprintf(
                stderr,
                "Button owned mode=%u completed=%d raw=%d native=%d call=%d error=%d/%s "
                "hook=%s/%s/%u cause=%d/%s owner=%s site=%s/%s/%d\n",
                mode, (int)completed, (int)s->raw, (int)s->result.ownership_status, s->call != NULL,
                (int)s->error.status, s->error.operation == NULL ? "null" : s->error.operation,
                s->error.hook_class == NULL ? "null" : s->error.hook_class,
                s->error.hook_method == NULL ? "null" : s->error.hook_method,
                s->error.hook_bytecode, (int)s->error.cause.status,
                s->error.cause.operation == NULL ? "null" : s->error.cause.operation,
                s->result.ownership_error.operation == NULL ? "null"
                                                            : s->result.ownership_error.operation,
                s->result.ownership_error.site.class_name == NULL
                    ? "null"
                    : s->result.ownership_error.site.class_name,
                s->result.ownership_error.site.method == NULL
                    ? "null"
                    : s->result.ownership_error.site.method,
                s->result.ownership_error.site.pc);
        CHECK(completed && s->call == NULL && s->raw == MC_WORLD_STORAGE_OK &&
              s->result.ownership_status == MC_WORLD_STORAGE_OK);
        CHECK(button_cell(world, mode == 0 ? 77 : 0, mode == 0 ? 2 : 0));
        CHECK(world->fields.b->count == items + mode);
        CHECK(mc_world_mutation_execution_native_close(s->call) == MC_WORLD_STORAGE_OK);
        CHECK(mc_world_mutation_execution_retire(&s->call) == MC_WORLD_STORAGE_OK);
        CHECK(mc_entity_tick_execution_pop_world(&s->execution, &s->world, false) ==
              MC_WORLD_STORAGE_OK);
        CHECK(mc_entity_tick_execution_retire(&s->execution) == MC_WORLD_STORAGE_OK);
        CHECK(mc_math_execution_retire(&s->math) == MC_MATH_CLASS_OK);
        CHECK(world->active_calls == 0 && world->local_leases == 0);
    }
    ok = true;
cleanup:
    if (s != NULL &&
        (s->call != NULL || mc_math_classes_release(&s->math_owner, NULL) != MC_MATH_CLASS_OK))
        return false;
    free(s);
    return ok;
}

int main(int argc, char **argv) {
    int result = 1;
    fixture *f = NULL;
    char root[8192];
    const uint16_t title[] = {'B', 'u', 't', 't', 'o', 'n'};
    if (argc != 3 || strcmp(argv[1], "world-button") != 0 ||
        !decode_path(argv[2], root, sizeof(root)) || !mc_math_trig_init(&trig))
        return 1;
    f = calloc(1, sizeof(*f));
    CHECK(f != NULL && mc_world_regions_create(NULL, &f->regions, NULL) == MC_WORLD_STORAGE_OK);
    CHECK(mc_materials_create(&f->materials));
    CHECK(mc_java_random_profile_create(4u * 1024u * 1024u, &f->profile) ==
          MC_JAVA_RANDOM_PROFILE_OK);
    CHECK(mc_world_info_name_copy((mc_nbt_string){title, COUNT(title)}, SIZE_MAX, &f->name) ==
          MC_WORLD_INFO_OK);
    CHECK(mc_item_stack_allocate(&f->stack) == MC_ITEM_STACK_OK &&
          mc_item_stack_construct(f->stack, 262, 5, 7) == MC_ITEM_STACK_OK);
    for (size_t side = 0; side < 2; ++side) {
        resources *r = &f->sources[side];
        r->streams[0] = (stream){.bytes = language, .length = sizeof(language) - 1u};
        r->streams[1] = (stream){.bytes = language};
        r->streams[2] = (stream){.bytes = language};
        r->api = (mc_registry_resources){r, open_resource, close_resource, ready_resource};
        const mc_registry_options options = {side == 0 ? MC_REGISTRY_CLIENT : MC_REGISTRY_SERVER,
                                             f->profile, f->materials, 0, &r->api};
        CHECK(mc_registry_classes_allocate(&options, &f->registry[side], NULL) == MC_REGISTRY_OK);
        CHECK(mc_world_runtime_classes_create(
                  side == 0 ? MC_WORLD_INFO_CLIENT : MC_WORLD_INFO_SERVER, f->profile, &trig,
                  &f->classes[side], NULL) == MC_WORLD_STORAGE_OK);
        CHECK(mc_world_runtime_classes_bind_registry(f->classes[side], f->registry[side], NULL) ==
              MC_REGISTRY_OK);
        CHECK(mc_entity_classes_create(side == 0 ? MC_ENTITY_CLIENT : MC_ENTITY_SERVER, f->profile,
                                       NULL, &f->entity_classes[side]) == MC_ENTITY_OK);
        CHECK(mc_world_runtime_classes_bind_entities(f->classes[side], f->entity_classes[side]) ==
              MC_ENTITY_OK);
        CHECK(mc_registry_classes_initialize_blocks(f->registry[side], NULL) == MC_REGISTRY_OK &&
              r->opens == 3 && r->closes == 1 && !r->bad);
    }
    for (size_t slot = 0; slot < WORLD_COUNT; ++slot)
        CHECK(plate_open_store(f, slot, root) && plate_world(f, slot));
    CHECK(button_releases(f) && button_placement(f) && button_pulses(f) &&
          button_support_masks(f) && button_owned_neighbors(f));
    result = 0;
cleanup:
    if (!plate_cleanup(f)) {
        fputs("Button cleanup refused; surviving owners retained\n", stderr);
        return 1;
    }
    if (result == 0 && printf("PASS: %u Button checks (world-button)\n", checks) < 0)
        result = 1;
    return result;
}
