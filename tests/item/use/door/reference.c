/* Genuine Item/Player/World owners for HU and its reached LE predicate. */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
int mc_door_statistics_fixture_main(int, char **);
#define main mc_door_statistics_fixture_main
#include "../../../client/statistics/test_player_dispatch.c"
#undef main

#include "../../../../src/inventory/internal.h"
#include "../../../../src/inventory/player/source_internal.h"
#include "../../../../src/item/registry/registry_internal.h"
#include "../../../../src/item/stack/source_internal.h"
#include "../../../../src/item/use/door/door_internal.h"
#include "../../../../src/world/chunk/object_state_internal.h"
#include "../../../../src/world/runtime/construction_internal.h"
#include "../../../../src/world/runtime/lighting_internal.h"
#include "../../../../src/world/runtime/runtime_internal.h"
#include "../../../../src/world/runtime/world_access_internal.h"
#include "../../../../src/world/storage/generated_internal.h"
#include "../../../../src/world/storage/objects_internal.h"
#include "mc/world/runtime/placement.h"
#include <ctype.h>
#include <inttypes.h>
#include <limits.h>
#include <stdarg.h>
#include <sys/stat.h>

typedef struct door_event {
    int32_t xyz[6], halves[4], count;
    bool range, editing, level;
    const char *role;
} door_event;

typedef struct door_fixture {
    fixture *f;
    mc_chunk_state *chunk;
    mc_math_classes *math;
    mc_item_stack *stack;
    mc_inventory_player *inventory;
    mc_java_random *item_random;
    const mc_item *item;
    mc_world_access *access;
    mc_world_access_receipt *receipt;
    mc_item_use_call *call;
    mc_world_placement_error *activation_error;
    int32_t y, fault;
    size_t cells, ranges;
    bool busy_checked, activation_mode;
    door_event events[4096];
    size_t event_count;
} door_fixture;

static size_t door_index(int32_t x, int32_t y, int32_t z) {
    return ((size_t)x * 16u + (size_t)z) * 128u + (size_t)y;
}

static void door_put(door_fixture *d, int32_t x, int32_t y, int32_t z, int32_t id,
                     int32_t metadata) {
    if (x < 0 || x >= 16 || y < 0 || y >= 128 || z < 0 || z >= 16)
        return;
    const size_t index = door_index(x, y, z);
    const unsigned shift = (unsigned)(index & 1u) * 4u;
    d->chunk->data->blocks[index] = (uint8_t)id;
    d->chunk->data->metadata[index >> 1] =
        (uint8_t)((d->chunk->data->metadata[index >> 1] & ~(15u << shift)) |
                  (((uint32_t)metadata & 15u) << shift));
}

static void door_read_cell(const door_fixture *d, int32_t x, int32_t y, int32_t z, int32_t out[2]) {
    out[0] = out[1] = 0;
    if (x < 0 || x >= 16 || y < 0 || y >= 128 || z < 0 || z >= 16)
        return;
    const size_t index = door_index(x, y, z);
    out[0] = d->chunk->data->blocks[index];
    out[1] =
        (int32_t)(((unsigned)d->chunk->data->metadata[index >> 1] >> ((index & 1u) * 4u)) & 15u);
}

static bool door_cell_is(const door_fixture *d, int32_t y, int32_t id, int32_t metadata) {
    int32_t cell[2];
    door_read_cell(d, 8, y, 8, cell);
    return cell[0] == id && cell[1] == metadata;
}

#include "activation_cases.inc"
#include "neighbor_cases.inc"

static bool door_observe(door_fixture *d, bool range, const int32_t xyz[6]) {
    if (d->event_count == sizeof(d->events) / sizeof(*d->events))
        return false;
    door_event *event = &d->events[d->event_count++];
    event->range = range;
    event->level = false;
    memcpy(event->xyz, xyz, sizeof(event->xyz));
    door_read_cell(d, 8, d->y, 8, event->halves);
    door_read_cell(d, 8, mc_java_i32_add(d->y, 1), 8, event->halves + 2);
    event->editing = d->f->world->fields.o;
    return mc_item_stack_source_count_get(d->stack, &event->count) == MC_ITEM_STACK_OK;
}

static mc_world_storage_status door_throw(door_fixture *d, mc_world_storage_error *cause,
                                          mc_world_access_failure *failure) {
    if (d->receipt != NULL)
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    const mc_world_storage_status status =
        mc_world_access_receipt_create(d->access, NULL, &d->receipt, failure, cause);
    if (status != MC_WORLD_STORAGE_OK)
        return status;
    d->receipt->exception_class = "java/lang/IllegalStateException";
    *cause = (mc_world_storage_error){MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                      "authored Door observer exception", 0};
    return cause->status;
}

static mc_world_storage_status door_cell_callback(void *context, mc_world_runtime *world, int32_t x,
                                                  int32_t y, int32_t z,
                                                  mc_world_storage_error *cause,
                                                  mc_world_access_failure *failure) {
    door_fixture *d = context;
    ++d->cells;
    const int32_t xyz[] = {x, y, z, 0, 0, 0};
    if (world != d->f->world || !door_observe(d, false, xyz))
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    if (x != 8 || z != 8 || (y != d->y && y != mc_java_i32_add(d->y, 1)))
        return MC_WORLD_STORAGE_OK;
    if (!d->busy_checked && d->call != NULL) {
        mc_item_use_error cleanup;
        d->busy_checked = mc_item_use_retire(&d->call, &cleanup) == MC_ITEM_USE_BUSY &&
                          d->call != NULL && cleanup.cleanup.status == MC_WORLD_STORAGE_BUSY;
        if (!d->busy_checked)
            return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    }
    if (!d->busy_checked && d->activation_error != NULL) {
        d->busy_checked = !mc_world_placement_error_retire(d->activation_error);
        if (!d->busy_checked)
            return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    }
    if (!d->activation_mode && d->fault == 6 && y == d->y) {
        int32_t lower[2];
        door_read_cell(d, x, y, z, lower);
        door_put(d, x, mc_java_i32_add(y, 1), z, lower[0], mc_java_i32_add(lower[1], 8));
    }
    const int upper_fault = d->activation_mode ? 3 : 5;
    if ((d->fault == 4 && y == d->y) || (d->fault == upper_fault && y == mc_java_i32_add(d->y, 1)))
        return door_throw(d, cause, failure);
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status door_level_callback(void *context, mc_world_runtime *world,
                                                   mc_entity *player, int32_t effect, int32_t x,
                                                   int32_t y, int32_t z, int32_t data,
                                                   mc_world_storage_error *cause,
                                                   mc_world_access_failure *failure) {
    door_fixture *d = context;
    if (world != d->f->world || d->event_count == sizeof(d->events) / sizeof(*d->events))
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    door_event *event = &d->events[d->event_count++];
    event->level = true;
    event->role = player == NULL ? "null" : player == d->f->player ? "same" : "other";
    event->xyz[0] = effect;
    event->xyz[1] = x;
    event->xyz[2] = y;
    event->xyz[3] = z;
    event->xyz[4] = data;
    if (d->activation_mode && d->fault == 5)
        return door_throw(d, cause, failure);
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status door_range_callback(void *context, mc_world_runtime *world,
                                                   int32_t x1, int32_t y1, int32_t z1, int32_t x2,
                                                   int32_t y2, int32_t z2,
                                                   mc_world_storage_error *cause,
                                                   mc_world_access_failure *failure) {
    (void)world;
    (void)cause;
    (void)failure;
    door_fixture *d = context;
    ++d->ranges;
    const int32_t xyz[] = {x1, y1, z1, x2, y2, z2};
    return door_observe(d, true, xyz) ? MC_WORLD_STORAGE_OK : MC_WORLD_STORAGE_INVALID_ARGUMENT;
}

static bool door_create(door_fixture *d, const char *resources, const char *directory) {
#ifdef _WIN32
    CHECK(_mkdir(directory) == 0);
#else
    CHECK(mkdir(directory, 0700) == 0);
#endif
    d->f = calloc(1, sizeof(*d->f));
    CHECK(d->f != NULL && setup(d->f, resources, directory, true) &&
          mc_math_classes_create(SIZE_MAX, &d->math, NULL) == MC_MATH_CLASS_OK);
    d->inventory = d->f->player->local_player->fields.player.c;
    uint8_t *blocks = calloc(MC_CHUNK_BLOCKS, 1);
    mc_world_chunk *chunk = NULL;
    CHECK(blocks != NULL &&
          mc_world_store_create_generated(d->f->store, d->f->world, 0, 0, 0, &blocks,
                                          MC_CHUNK_BLOCKS, &chunk, NULL) == MC_WORLD_STORAGE_OK &&
          blocks == NULL);
    d->chunk = mc_world_chunk_state(chunk);
    const mc_chunk_acquire_context *acquisition = mc_world_runtime_acquisition(d->f->world);
    CHECK(d->chunk != NULL && acquisition != NULL && acquisition->cache->count == 0 &&
          mc_chunk_cache_publish(acquisition->cache, 0, 0, d->chunk));
    const mc_world_access_source_callbacks callbacks = {
        .cell = door_cell_callback, .range = door_range_callback, .auxiliary = door_level_callback};
    CHECK(mc_world_access_source_create(&callbacks, d, &d->access, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(d->f->world, d->access, NULL) == MC_WORLD_STORAGE_OK);
    return true;
}

static bool door_reset(door_fixture *d, int32_t kind, int32_t count, float yaw) {
    CHECK(d->call == NULL && d->receipt == NULL);
    memset(d->chunk->data->blocks, 0, MC_CHUNK_BLOCKS);
    memset(d->chunk->data->metadata, 0, MC_CHUNK_NIBBLE_BYTES);
    memset(d->chunk->data->block_light, 0, MC_CHUNK_NIBBLE_BYTES);
    memset(d->chunk->data->skylight, 0, MC_CHUNK_NIBBLE_BYTES);
    memset(d->chunk->data->heightmap, 64, MC_CHUNK_HEIGHTMAP_BYTES);
    d->chunk->data->minimum_height = 64;
    for (int32_t x = 0; x < 16; ++x)
        for (int32_t z = 0; z < 16; ++z) {
            door_put(d, x, 63, z, 1, 0);
            for (int32_t y = 64; y < 128; ++y) {
                const size_t index = door_index(x, y, z);
                d->chunk->data->skylight[index >> 1] |= (uint8_t)(15u << ((index & 1u) * 4u));
            }
        }
    CHECK(mc_world_runtime_light_list_clear(d->f->world, NULL) == MC_WORLD_STORAGE_OK);
    mc_item_stack_release(d->stack);
    d->stack = NULL;
    CHECK(mc_item_stack_allocate(&d->stack) == MC_ITEM_STACK_OK &&
          mc_item_stack_construct(d->stack, kind == 0 ? 324 : 330, count, 0) == MC_ITEM_STACK_OK &&
          mc_inventory_player_source_set(d->f->player->local_player->fields.player.c, 0, d->stack,
                                         NULL) == MC_INVENTORY_OK &&
          mc_registry_item_static_get(d->f->app.registry, kind == 0 ? "at" : "az", &d->item,
                                      NULL) == MC_REGISTRY_OK &&
          d->item != NULL && d->item->kind == MC_ITEM_DOOR);
    CHECK(mc_registry_item_b_get(d->f->app.registry, &d->item_random, NULL) == MC_REGISTRY_OK &&
          d->item_random != NULL);
    mc_java_random_reseed(d->item_random, 37);
    mc_java_random_reseed(d->f->world->fields.r, 2468);
    mc_java_random_reseed(d->f->player->random, 38);
    d->f->player->base.yaw = yaw;
    d->f->world->fields.B = false;
    d->f->world->fields.o = false;
    d->y = 64;
    d->fault = 0;
    d->cells = d->ranges = 0;
    d->event_count = 0;
    d->busy_checked = false;
    return true;
}

static bool door_close_call(door_fixture *d) {
    if (d->receipt != NULL)
        CHECK(mc_world_access_receipt_retire(&d->receipt, NULL) == MC_WORLD_STORAGE_BUSY);
    CHECK(mc_item_use_retire(&d->call, NULL) == MC_ITEM_USE_OK && d->call == NULL &&
          mc_item_use_retire(&d->call, NULL) == MC_ITEM_USE_OK &&
          mc_world_access_receipt_retire(&d->receipt, NULL) == MC_WORLD_STORAGE_OK &&
          d->f->world->active_calls == 0 && d->f->world->local_leases == 0);
    return true;
}

static bool door_controls(door_fixture *d) {
    const mc_item_use_context context = {.math = d->math,
                                         .world_code_classes = d->f->app.world_classes};
    mc_item_use_error error;
    mc_item_use_state state;
    CHECK(door_reset(d, 0, 1, 0));
    CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, NULL, NULL, NULL, 8, 63, 8, 0,
                                 &context, &d->call, &error) == MC_ITEM_USE_OK &&
          mc_item_use_inspect(d->call, &state) && state.returned && !state.result &&
          state.source_pc == 7 && door_close_call(d));
    CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, NULL, NULL, NULL, 8, 126, 8, 1,
                                 &context, &d->call, &error) == MC_ITEM_USE_OK &&
          mc_item_use_inspect(d->call, &state) && state.returned && !state.result &&
          state.source_pc == 50 && error.placement != NULL && error.placement->site.pc == 7 &&
          door_close_call(d));
    mc_math_class_state math;
    CHECK(mc_math_classes_state(d->math, &math, NULL) == MC_MATH_CLASS_OK &&
          math.phase == MC_MATH_CLASS_COLD && math.holds == 1);
    for (int blocker = 0; blocker < 3; ++blocker) {
        CHECK(door_reset(d, 0, 1, 0));
        door_put(d, 8, blocker == 0 ? 63 : blocker == 1 ? 64 : 65, 8, blocker == 0 ? 0 : 1, 0);
        CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, d->stack, NULL, d->f->world, 8,
                                     63, 8, 1, &context, &d->call, &error) == MC_ITEM_USE_OK &&
              mc_item_use_inspect(d->call, &state) && state.returned && !state.result &&
              state.predicate_returned && !state.can_place && !state.count_read &&
              !state.door.suppression_set && d->cells == 0 && door_close_call(d));
    }
    for (int direction = 0; direction < 4; ++direction) {
        CHECK(door_reset(d, direction & 1, 1, (float)(direction * 90)));
        const int32_t metadata = (direction + 1) & 3;
        CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, d->stack, d->f->player,
                                     d->f->world, 8, 63, 8, 1, &context, &d->call,
                                     &error) == MC_ITEM_USE_OK &&
              mc_item_use_inspect(d->call, &state) && state.returned && state.result &&
              state.door.lower_setter_returned && state.door.lower_setter_value &&
              state.door.upper_setter_returned && state.door.upper_setter_value &&
              state.door.lower_notification_returned && state.door.upper_notification_returned &&
              state.door.suppression_set && state.door.suppression_cleared &&
              !d->f->world->fields.o && state.count_stored && state.count_after == 0 &&
              !state.statistic_entered && d->busy_checked &&
              door_cell_is(d, 64, direction & 1 ? 71 : 64, metadata) &&
              door_cell_is(d, 65, direction & 1 ? 71 : 64, metadata + 8) && door_close_call(d));
    }
    const int32_t counts[] = {0, -1, INT32_MIN};
    for (size_t i = 0; i < sizeof(counts) / sizeof(*counts); ++i) {
        CHECK(door_reset(d, 0, counts[i], 0));
        CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, d->stack, d->f->player,
                                     d->f->world, 8, 63, 8, 1, &context, &d->call,
                                     &error) == MC_ITEM_USE_OK &&
              mc_item_use_inspect(d->call, &state) && state.returned && state.result &&
              state.count_after == mc_java_i32_sub(counts[i], 1) && door_close_call(d));
    }
    CHECK(door_reset(d, 0, 2, 0));
    d->fault = 6;
    CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, d->stack, d->f->player, d->f->world,
                                 8, 63, 8, 1, &context, &d->call, &error) == MC_ITEM_USE_OK &&
          mc_item_use_inspect(d->call, &state) && state.returned && state.result &&
          state.door.lower_setter_returned && state.door.lower_setter_value &&
          state.door.upper_setter_returned && !state.door.upper_setter_value &&
          state.door.lower_notification_returned && state.door.upper_notification_returned &&
          state.count_stored && state.count_after == 1 && door_cell_is(d, 64, 64, 1) &&
          door_cell_is(d, 65, 64, 9) && !d->f->world->fields.o && door_close_call(d));
    CHECK(door_reset(d, 0, 1, 0));
    CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, NULL, d->f->player, d->f->world, 8,
                                 63, 8, 1, &context, &d->call, &error) == MC_ITEM_USE_SOURCE_NULL &&
          mc_item_use_inspect(d->call, &state) && !state.returned && state.source_pc == 467 &&
          error.source_exception && !error.native_policy &&
          state.door.lower_notification_returned && state.door.upper_notification_returned &&
          door_cell_is(d, 64, 64, 1) && door_cell_is(d, 65, 64, 9) && !d->f->world->fields.o &&
          door_close_call(d));
    for (int fault = 4; fault <= 5; ++fault) {
        CHECK(door_reset(d, 0, 1, 0));
        d->fault = fault;
        CHECK(mc_item_use_door_begin(d->f->app.registry, d->item, d->stack, d->f->player,
                                     d->f->world, 8, 63, 8, 1, &context, &d->call,
                                     &error) == MC_ITEM_USE_WORLD &&
              mc_item_use_inspect(d->call, &state) && !state.returned &&
              state.source_pc == (fault == 4 ? 401u : 424u) && error.source_exception &&
              !state.wrapper_interrupted && state.wrapper_invocation.class_name == NULL &&
              !error.native_policy && error.exception_class != NULL &&
              strcmp(error.exception_class, "java/lang/IllegalStateException") == 0 &&
              d->receipt != NULL && state.door.suppression_set && !state.door.suppression_cleared &&
              !state.count_read && d->f->world->fields.o && door_cell_is(d, 64, 64, 1) &&
              door_cell_is(d, 65, fault == 4 ? 0 : 64, fault == 4 ? 0 : 9) && door_close_call(d) &&
              d->f->world->fields.o);
    }
    for (int fault = 4; fault <= 5; ++fault) {
        CHECK(door_reset(d, 0, 1, 0));
        d->fault = fault;
        CHECK(mc_item_use_on_block_with_context_begin(d->f->app.registry, d->stack, d->f->player,
                                                      d->f->world, 8, 63, 8, 1, &context, &d->call,
                                                      &error) == MC_ITEM_USE_WORLD &&
              mc_item_use_inspect(d->call, &state) && !state.returned &&
              state.wrapper_interrupted && state.wrapper_invocation.class_name != NULL &&
              strcmp(state.wrapper_invocation.class_name, "iz") == 0 &&
              state.wrapper_invocation.pc == 14 && error.site.class_name != NULL &&
              strcmp(error.site.class_name, "hu") == 0 &&
              error.site.pc == (fault == 4 ? 401u : 424u) && error.mutation != NULL &&
              door_close_call(d));
    }
    CHECK(door_reset(d, 0, 2, 0));
    CHECK(mc_item_use_on_block_with_context_begin(d->f->app.registry, d->stack, d->f->player,
                                                  d->f->world, 8, 63, 8, 1, &context, &d->call,
                                                  &error) == MC_ITEM_USE_OK &&
          mc_item_use_inspect(d->call, &state) && state.returned && state.result &&
          state.statistic_entered && state.statistic_returned && state.count_after == 1 &&
          !state.wrapper_interrupted && state.wrapper_invocation.pc == 14 && door_close_call(d));
    CHECK(door_reset(d, 0, 2, 0));
    mc_client_stats_writer *const writer = d->f->app.stats_writer;
    CHECK(writer != NULL);
    d->f->app.stats_writer = NULL;
    const mc_item_use_status late = mc_item_use_on_block_with_context_begin(
        d->f->app.registry, d->stack, d->f->player, d->f->world, 8, 63, 8, 1, &context, &d->call,
        &error);
    d->f->app.stats_writer = writer;
    CHECK(late == MC_ITEM_USE_PLAYER && mc_item_use_inspect(d->call, &state) && !state.returned &&
          state.count_stored && state.count_after == 1 && state.statistic_entered &&
          !state.statistic_returned && error.source_exception && !state.wrapper_interrupted &&
          state.wrapper_invocation.pc == 14 && error.site.class_name != NULL &&
          strcmp(error.site.class_name, "iz") == 0 && error.site.pc == 34 && door_close_call(d));
    return true;
}

static bool door_remove_observer(door_fixture *d) {
    if (d->access == NULL)
        return true;
    bool removed = false;
    CHECK(door_close_call(d) &&
          mc_world_runtime_remove_world_access(d->f->world, d->access, &removed, NULL) ==
              MC_WORLD_STORAGE_OK &&
          removed && mc_world_access_free(d->access, NULL) == MC_WORLD_STORAGE_OK);
    d->access = NULL;
    return true;
}

static bool door_destroy(door_fixture *d) {
    CHECK(door_close_call(d) && door_remove_observer(d));
    mc_item_stack_release(d->stack);
    mc_entity_release(d->f->player);
    d->f->player = NULL;
    CHECK(mc_world_runtime_retire_entity_containers(d->f->world, NULL) == MC_WORLD_STORAGE_OK);
    mc_chunk_cache *cache = d->f->world->options.cache;
    CHECK(mc_chunk_cache_validate(cache) &&
          mc_chunk_pending_validate(d->f->world->options.pending) &&
          mc_chunk_pending_clear(d->f->world->options.pending) == MC_CHUNK_ACQUIRE_OK &&
          mc_chunk_cache_init(cache, cache->entries, cache->capacity, cache->insertions,
                              cache->insertion_capacity) &&
          mc_world_runtime_retire_world(d->f->world, NULL) == MC_WORLD_STORAGE_OK);
    while (mc_world_store_chunk_count(d->f->store) != 0) {
        mc_chunk_state *chunk = NULL;
        CHECK(mc_world_store_chunk_at(d->f->store, 0, &chunk, NULL) == MC_WORLD_STORAGE_OK &&
              mc_world_store_retire_chunk(d->f->store, chunk, NULL) == MC_WORLD_STORAGE_OK);
    }
    CHECK(mc_math_classes_release(&d->math, NULL) == MC_MATH_CLASS_OK && teardown(d->f));
    free(d->f);
    return true;
}

#include "projection.inc"
#include "retained_cases.inc"

static bool door_prepare_profile(door_fixture *d, const int32_t n[12]) {
    float yaw;
    memcpy(&yaw, &n[4], sizeof(yaw));
    CHECK(door_reset(d, n[2], n[7], yaw));
    d->y = mc_java_i32_add(n[5], 1);
    const int32_t upper = mc_java_i32_add(d->y, 1);
    memset(d->chunk->data->blocks, 0, MC_CHUNK_BLOCKS);
    for (int32_t x = 0; x < 16; ++x)
        for (int32_t z = 0; z < 16; ++z)
            door_put(d, x, n[5], z, 1, 0);
    const float rotated = yaw + 180.0f;
    const float multiplied = rotated * 4.0f;
    const float divided = multiplied / 360.0f;
    const int32_t direction = (int32_t)((uint32_t)mc_math_floor_double((double)divided - .5) & 3u);
    const int32_t dx = direction == 1   ? -1
                       : direction == 3 ? 1
                                        : 0,
                  dz = direction == 0   ? 1
                       : direction == 2 ? -1
                                        : 0;
    if (n[6] == 1)
        door_put(d, 8, n[5], 8, 0, 0);
    if (n[6] >= 2 && n[6] <= 5)
        door_put(d, 8, (n[6] & 1) == 0 ? d->y : upper, 8, n[6] < 4 ? 1 : 31, 0);
    if (n[6] == 6) {
        door_put(d, 8 + dx, d->y, 8 + dz, 1, 0);
        door_put(d, 8 + dx, upper, 8 + dz, 1, 0);
    }
    const int32_t id = n[2] == 0 ? 64 : 71;
    if (n[6] == 7 || n[6] == 9 || n[6] == 10) {
        const int32_t left_id = n[6] == 10 ? (n[2] == 0 ? 71 : 64) : id;
        door_put(d, 8 - dx, d->y, 8 - dz, left_id, 0);
        door_put(d, 8 - dx, upper, 8 - dz, left_id, 8);
    }
    if (n[6] == 8 || n[6] == 9) {
        door_put(d, 8 + dx, d->y, 8 + dz, id, 0);
        door_put(d, 8 + dx, upper, 8 + dz, id, 8);
    }
    if (n[6] == 11)
        door_put(d, 8 - dx, upper, 8 - dz, id, 8);
    mc_chunk_data *data = d->chunk->data;
    memset(data->skylight, 0, MC_CHUNK_NIBBLE_BYTES);
    data->minimum_height = 128;
    for (int32_t x = 0; x < 16; ++x)
        for (int32_t z = 0; z < 16; ++z) {
            int32_t height = 128;
            while (height > 0 && data->blocks[door_index(x, height - 1, z)] != 1)
                --height;
            data->heightmap[(size_t)z * 16u + (size_t)x] = (uint8_t)height;
            if (height < data->minimum_height)
                data->minimum_height = height;
            for (int32_t y = height; y < 128; ++y) {
                const size_t index = door_index(x, y, z);
                data->skylight[index >> 1] |= (uint8_t)(15u << ((index & 1u) * 4u));
            }
        }
    d->f->world->fields.B = n[8] != 0;
    d->f->world->fields.o = n[9] != 0;
    d->fault = n[10];
    return true;
}

static bool door_profile(const char *resources, const int32_t n[12], size_t *calls) {
    CHECK(n[1] >= 0 && n[1] <= 1 && n[2] >= 0 && n[2] <= 1 && n[6] >= 0 && n[6] <= 11 &&
          n[8] >= 0 && n[8] <= 1 && n[9] >= 0 && n[9] <= 1 && n[10] >= 0 && n[10] <= 5 &&
          (n[1] == 0 || n[10] != 3) && n[11] >= 1 && n[11] <= 2);
    door_fixture *d = calloc(1, sizeof(*d));
    door_json *before = malloc(sizeof(*before)), *after = malloc(sizeof(*after));
    char directory[48];
    CHECK(d != NULL && before != NULL && after != NULL &&
          snprintf(directory, sizeof(directory), "case%d", n[0]) > 0 &&
          door_create(d, resources, directory) && door_prepare_profile(d, n));
    const mc_item_use_context context = {.math = d->math,
                                         .world_code_classes = d->f->app.world_classes};
    for (int32_t step = 0; step < n[11]; ++step) {
        CHECK(door_state_json(d, before));
        mc_item_use_error error;
        const mc_item_use_status status =
            n[1] == 0
                ? mc_item_use_door_begin(d->f->app.registry, d->item, n[10] == 3 ? NULL : d->stack,
                                         n[10] == 2 ? NULL : d->f->player,
                                         n[10] == 1 ? NULL : d->f->world, 8, n[5], 8, n[3],
                                         &context, &d->call, &error)
                : mc_item_use_on_block_with_context_begin(d->f->app.registry, d->stack,
                                                          n[10] == 2 ? NULL : d->f->player,
                                                          n[10] == 1 ? NULL : d->f->world, 8, n[5],
                                                          8, n[3], &context, &d->call, &error);
        mc_item_use_state state;
        CHECK(mc_item_use_inspect(d->call, &state) && door_state_json(d, after));
        const bool returned = status == MC_ITEM_USE_OK && state.returned;
        CHECK(returned || !error.source_exception || error.exception_class != NULL);
        printf("DOOR_NATIVE {\"case\":%d,\"step\":%d,\"returned\":%s,\"result\":%s,"
               "\"exception\":\"%s\",\"pc\":%u,\"before\":%s,\"after\":%s}\n",
               n[0], step, dj_bool(returned), returned ? dj_bool(state.result) : "null",
               returned                 ? "NONE"
               : error.source_exception ? error.exception_class
                                        : "NATIVE",
               state.wrapper_interrupted ? state.wrapper_invocation.pc : error.site.pc,
               before->bytes, after->bytes);
        CHECK(fflush(stdout) == 0 && door_close_call(d));
        ++*calls;
    }
    CHECK(door_destroy(d));
    free(before);
    free(after);
    free(d);
    return true;
}

static bool door_activation_profile(const char *, const int32_t[12], size_t *);

static bool door_profiles(const char *resources, const char *path, bool activation,
                          size_t *profiles, size_t *calls) {
    FILE *input = fopen(path, "rb");
    CHECK(input != NULL);
    char line[1024];
    while (fgets(line, sizeof(line), input) != NULL) {
        int32_t n[12];
        int consumed = 0;
        CHECK(strchr(line, '\n') != NULL &&
              sscanf(line,
                     "%" SCNd32 " %" SCNd32 " %" SCNd32 " %" SCNd32 " %" SCNd32 " %" SCNd32
                     " %" SCNd32 " %" SCNd32 " %" SCNd32 " %" SCNd32 " %" SCNd32 " %" SCNd32 " %n",
                     &n[0], &n[1], &n[2], &n[3], &n[4], &n[5], &n[6], &n[7], &n[8], &n[9], &n[10],
                     &n[11], &consumed) == 12);
        for (const char *tail = line + consumed; *tail != 0; ++tail)
            CHECK(isspace((unsigned char)*tail));
        CHECK(n[0] >= 0 && (size_t)n[0] == *profiles &&
              (activation ? door_activation_profile(resources, n, calls)
                          : door_profile(resources, n, calls)));
        ++*profiles;
    }
    CHECK(!ferror(input) && fclose(input) == 0 && *profiles != 0);
    return true;
}

#include "activation_reference.inc"

#ifndef MC_DOOR_REFERENCE_ENTRY
#define MC_DOOR_REFERENCE_ENTRY main
#endif
int MC_DOOR_REFERENCE_ENTRY(int argc, char **argv) {
    if (argc < 3 || argc > 5 || (argc == 5 && strcmp(argv[4], "activation") != 0) ||
        CD(argv[2]) != 0 || !mc_math_trig_init(&trig))
        return 2;
    size_t profiles = 0, calls = 0;
    if (argc >= 4 && strcmp(argv[3], "--controls") != 0 &&
        !door_profiles(argv[1], argv[3], argc == 5, &profiles, &calls))
        return 1;
    door_fixture *d = calloc(1, sizeof(*d));
    if (d == NULL || !door_create(d, argv[1], "door-controls") || !door_controls(d) ||
        !door_remove_observer(d) || !door_retained_controls(d) || !door_activation_controls(d) ||
        !door_neighbor_controls(d) || !door_destroy(d))
        return 1;
    free(d);
    printf("Door native: %zu checks; %zu profiles; %zu calls; HU/LE controls\n", checks, profiles,
           calls);
    return 0;
}
