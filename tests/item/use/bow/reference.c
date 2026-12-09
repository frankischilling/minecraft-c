/* Prepared direct QZ/IX observations over genuine application/game owners. */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
int mc_bow_statistics_fixture_main(int, char **);
#define main mc_bow_statistics_fixture_main
#include "../../../client/statistics/test_player_dispatch.c"
#undef main

#include "../../../../src/core/java/random_profile_internal.h"
#include "../../../../src/entity/arrow/internal.h"
#include "../../../../src/entity/construction_internal.h"
#include "../../../../src/inventory/internal.h"
#include "../../../../src/inventory/player/source_internal.h"
#include "../../../../src/item/stack/source_internal.h"
#include "../../../../src/item/use/bow/bow_internal.h"
#include "../../../../src/world/chunk/object_state_internal.h"
#include "../../../../src/world/runtime/construction_internal.h"
#include "../../../../src/world/runtime/runtime_internal.h"
#include "../../../../src/world/runtime/world_access_internal.h"
#include "../../../../src/world/storage/objects_internal.h"
#include "mc/block/registry/runtime.h"
#include "mc/client/controller/use.h"
#include "mc/entity/arrow/construction.h"
#include "mc/world/runtime/chunks.h"
#include "mc/world/runtime/entities.h"
#include <inttypes.h>
#include <stdarg.h>
#include <sys/stat.h>

typedef struct bow_json {
    char bytes[32768];
    size_t length;
    bool good;
} bow_json;

typedef struct bow_observer {
    fixture *f;
    mc_inventory_player *inventory;
    mc_item_stack *bow, *one, *two;
    mc_java_random *item_random;
    mc_world_chunk *chunk;
    mc_world_access *access;
    mc_world_access_receipt *receipt;
    mc_item_use_call *call;
    int mode;
    bool bad;
    bow_json sounds[4], publications[4];
    size_t sound_count, publication_count;
} bow_observer;

#include "controller_cases.inc"
#include "projection.inc"

static mc_world_storage_status bow_observer_failure(bow_observer *o, mc_world_storage_error *cause,
                                                    mc_world_access_failure *failure) {
    if (o->receipt != NULL)
        return MC_WORLD_STORAGE_UNSUPPORTED_STATE;
    const mc_world_storage_status status =
        mc_world_access_receipt_create(o->access, NULL, &o->receipt, failure, cause);
    if (status != MC_WORLD_STORAGE_OK)
        return status;
    o->receipt->exception_class = "java/lang/IllegalStateException";
    *cause = (mc_world_storage_error){MC_WORLD_STORAGE_UNSUPPORTED_STATE,
                                      "authored Bow observer exception", 0};
    return cause->status;
}

static mc_world_storage_status bow_sound_callback(void *context, mc_world_runtime *world,
                                                  const mc_registry_string *name, double x,
                                                  double y, double z, float volume, float pitch,
                                                  mc_world_storage_error *cause,
                                                  mc_world_access_failure *failure) {
    bow_observer *o = context;
    if (o->sound_count >= 4 || world != o->f->world) {
        o->bad = true;
        return MC_WORLD_STORAGE_UNSUPPORTED_STATE;
    }
    bow_json *json = &o->sounds[o->sound_count++];
    bj_init(json);
    mc_registry_string_view text;
    if (!mc_registry_string_read(name, &text) || text.length != 10) {
        o->bad = true;
        return MC_WORLD_STORAGE_UNSUPPORTED_STATE;
    }
    const char expected[] = "random.bow";
    for (size_t i = 0; i < text.length; ++i)
        if (text.units[i] != (uint16_t)expected[i])
            o->bad = true;
    bj_put(json,
           "{\"name\":\"random.bow\",\"position\":[\"%016" PRIx64 "\",\"%016" PRIx64
           "\",\"%016" PRIx64 "\"],\"volume\":\"%08" PRIx32 "\",\"pitch\":\"%08" PRIx32 "\"}",
           bd(x), bd(y), bd(z), bf(volume), bf(pitch));
    if (!json->good)
        o->bad = true;
    if (o->mode == 1)
        return bow_observer_failure(o, cause, failure);
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status bow_added_callback(void *context, mc_world_runtime *world,
                                                  mc_entity *arrow, mc_world_storage_error *cause,
                                                  mc_world_access_failure *failure) {
    bow_observer *o = context;
    if (o->publication_count >= 4 || world != o->f->world || !mc_entity_has_arrow(arrow)) {
        o->bad = true;
        return MC_WORLD_STORAGE_UNSUPPORTED_STATE;
    }
    bow_json *json = &o->publications[o->publication_count++];
    bj_init(json);
    const bool world_contains = bow_world_contains(o->f->world, arrow);
    const bool chunk_contains = bow_chunk_contains(o->chunk, arrow);
    bj_put(json,
           "{\"world_contains\":%s,\"chunk_contains\":%s,\"chunk_flag\":%s,"
           "\"chunk_coordinate\":[%d,%d,%d],\"world_entities\":%zu,\"arrow\":",
           bz(world_contains), bz(chunk_contains), bz(arrow->base.bF), arrow->base.bG,
           arrow->base.bH, arrow->base.bI, world->fields.b->count);
    bow_arrow_json(json, arrow, o->f);
    bj_put(json, "}");
    if (!world_contains || !chunk_contains || !arrow->base.bF || !json->good)
        o->bad = true;
    if (o->mode == 2)
        return bow_observer_failure(o, cause, failure);
    return MC_WORLD_STORAGE_OK;
}

static bool bow_stack(mc_item_stack **out, int32_t id, int32_t count, int32_t damage) {
    CHECK(mc_item_stack_allocate(out) == MC_ITEM_STACK_OK &&
          mc_item_stack_construct(*out, id, count, damage) == MC_ITEM_STACK_OK);
    return true;
}

static bool bow_prepare(bow_observer *o, const char *resources, const int32_t n[13],
                        mc_math_classes **math) {
    fixture *f = o->f;
    char directory[48];
    CHECK(snprintf(directory, sizeof(directory), "case%d", n[0]) > 0);
#ifdef _WIN32
    CHECK(_mkdir(directory) == 0);
#else
    CHECK(mkdir(directory, 0700) == 0);
#endif
    CHECK(setup(f, resources, directory, true) &&
          mc_math_classes_create(SIZE_MAX, math, NULL) == MC_MATH_CLASS_OK);
    mc_chunk_state *state = NULL;
    CHECK(mc_world_runtime_get(f->world, 0, 0, &state) == MC_CHUNK_ACQUIRE_OK && state != NULL &&
          state->data != NULL);
    o->chunk = mc_world_store_chunk_object(f->store, state);
    CHECK(o->chunk != NULL);
    memset(state->data->blocks, 0, MC_CHUNK_BLOCKS);
    mc_entity_position_rotation_error position;
    CHECK(mc_entity_source_position_rotation(f->player, n[12] ? 64.01 : 8.5, 65.5, 8.5,
                                             n[12] ? 0.f : 30.f, n[12] ? 0.f : 10.f,
                                             &position) == MC_ENTITY_OK);
    bool inserted = false;
    CHECK(mc_world_runtime_insert_entity(f->world, f->player, &inserted, NULL) ==
              MC_WORLD_STORAGE_OK &&
          inserted);
    o->inventory = f->player->local_player->fields.player.c;
    CHECK(bow_stack(&o->bow, 261, 1, 19) &&
          mc_inventory_player_source_set(o->inventory, 0, o->bow, NULL) == MC_INVENTORY_OK);
    if (n[4] != -1) {
        CHECK(bow_stack(&o->one, 262, n[5], n[8]) &&
              mc_inventory_player_source_set(o->inventory, n[4] == -2 ? 36 : n[4], o->one, NULL) ==
                  MC_INVENTORY_OK);
    }
    if (n[6] != -1) {
        CHECK(bow_stack(&o->two, 262, n[7], 0) &&
              mc_inventory_player_source_set(o->inventory, n[6], o->two, NULL) == MC_INVENTORY_OK);
    }
    o->inventory->selected = n[9];
    o->inventory->changed = false;
    CHECK(mc_registry_item_b_get(f->app.registry, &o->item_random, NULL) == MC_REGISTRY_OK &&
          o->item_random != NULL);
    mc_java_random_reseed(o->item_random, 37);
    mc_java_random_reseed(f->world->fields.r, 2468);
    mc_java_random_reseed(f->player->random, 38);
    atomic_store(&f->app.profile->math->state, UINT64_C(0x5deece66d));
    f->world->fields.B = n[2] != 0;
    o->mode = n[3];
    if (o->mode == 5)
        f->player->local_player->fields.player.c = NULL;
    const mc_world_access_source_callbacks callbacks = {.sound = bow_sound_callback,
                                                        .entity_added = bow_added_callback};
    CHECK(mc_world_access_source_create(&callbacks, o, &o->access, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(f->world, o->access, NULL) == MC_WORLD_STORAGE_OK);
    return true;
}

static bool bow_profile(const char *resources, const int32_t n[13]) {
    fixture *f = calloc(1, sizeof(*f));
    bow_observer *o = calloc(1, sizeof(*o));
    bow_json *before = malloc(sizeof(*before)), *after = malloc(sizeof(*after));
    mc_math_classes *math = NULL;
    CHECK(f != NULL && o != NULL && before != NULL && after != NULL);
    o->f = f;
    CHECK(bow_prepare(o, resources, n, &math));
    const mc_item *receiver = NULL;
    CHECK(mc_registry_item_static_get(f->app.registry, "i", &receiver, NULL) == MC_REGISTRY_OK &&
          receiver != NULL && receiver->kind == MC_ITEM_BOW);
    const mc_item_use_context context = {.math = math, .world_code_classes = f->app.world_classes};
    for (int32_t step = 0; step < n[11]; ++step) {
        CHECK(bow_state_json(before, o));
        bool returned, direct_result = false;
        const char *exception = "NONE";
        unsigned int pc;
        mc_item_stack *result = NULL;
        if (n[1] == 1) {
            mc_inventory_consume_error inventory;
            const mc_inventory_status status =
                mc_inventory_player_consume(o->inventory, 262, &direct_result, &inventory);
            returned = status == MC_INVENTORY_OK;
            pc = (unsigned int)inventory.site.pc;
            if (!returned)
                exception =
                    inventory.cause.exception_class ? inventory.cause.exception_class : "NATIVE";
        } else {
            mc_item_use_error error;
            const mc_item_use_status status = mc_item_use_bow_begin(
                f->app.registry, receiver, n[10] ? NULL : o->bow, n[3] == 3 ? NULL : f->world,
                n[3] == 4 ? NULL : f->player, &context, &o->call, &error);
            mc_item_use_state state;
            CHECK(o->call != NULL && mc_item_use_inspect(o->call, &state));
            returned = status == MC_ITEM_USE_OK && state.returned;
            pc = error.site.pc;
            result = state.result_stack;
            if (!returned)
                exception = error.source_exception ? error.exception_class : "NATIVE";
            if (state.bow.constructor_returned)
                CHECK(error.bow_arrow != NULL && error.bow_arrow->heading_returned &&
                      error.bow_arrow->gaussian_calls == 3 && error.bow_arrow->random_captured);
        }
        CHECK(bow_state_json(after, o) && !o->bad);
        printf("BOW_NATIVE {\"case\":%d,\"step\":%d,\"returned\":%s,\"result\":", n[0], step,
               bz(returned));
        if (!returned)
            fputs("null", stdout);
        else if (n[1] == 1)
            fputs(bz(direct_result), stdout);
        else {
            bow_json value;
            bj_init(&value);
            bj_put(&value, "{\"same_input\":%s,\"value\":", bz(result == (n[10] ? NULL : o->bow)));
            bow_stack_json(&value, result);
            bj_put(&value, "}");
            CHECK(value.good);
            fputs(value.bytes, stdout);
        }
        printf(",\"exception\":\"%s\",\"pc\":%u,\"before\":%s,\"after\":%s}\n", exception, pc,
               before->bytes, after->bytes);
        /* Registry diagnostics use the platform stream directly. Complete the
         * CRT record before the next independently constructed namespace logs. */
        CHECK(fflush(stdout) == 0);
        if (o->receipt != NULL)
            CHECK(mc_world_access_receipt_retire(&o->receipt, NULL) == MC_WORLD_STORAGE_BUSY);
        CHECK(mc_item_use_retire(&o->call, NULL) == MC_ITEM_USE_OK && o->call == NULL &&
              mc_world_access_receipt_retire(&o->receipt, NULL) == MC_WORLD_STORAGE_OK &&
              f->world->active_calls == 0 && f->world->local_leases == 0);
    }
    f->player->local_player->fields.player.c = o->inventory;
    if (n[0] == 26) {
        o->mode = 0;
        o->sound_count = o->publication_count = 0;
        CHECK(bow_controller_controls(f, math) && !o->bad);
    }
    bool removed = false;
    CHECK(mc_world_runtime_remove_world_access(f->world, o->access, &removed, NULL) ==
              MC_WORLD_STORAGE_OK &&
          removed && mc_world_access_free(o->access, NULL) == MC_WORLD_STORAGE_OK);
    mc_item_stack_release(o->bow);
    mc_item_stack_release(o->one);
    mc_item_stack_release(o->two);
    /* The imported statistics fixture has no loaded Chunks. Retire this
     * profile's actual published graph/cache/Chunk owners before its ordinary
     * teardown, without replaying lifecycle work or repairing source state. */
    mc_entity_release(f->player);
    f->player = NULL;
    CHECK(mc_world_runtime_retire_entity_containers(f->world, NULL) == MC_WORLD_STORAGE_OK);
    mc_chunk_cache *cache = f->world->options.cache;
    CHECK(mc_chunk_cache_validate(cache) && mc_chunk_pending_validate(f->world->options.pending) &&
          mc_chunk_pending_clear(f->world->options.pending) == MC_CHUNK_ACQUIRE_OK &&
          mc_chunk_cache_init(cache, cache->entries, cache->capacity, cache->insertions,
                              cache->insertion_capacity) &&
          mc_world_runtime_retire_world(f->world, NULL) == MC_WORLD_STORAGE_OK);
    while (mc_world_store_chunk_count(f->store) != 0) {
        mc_chunk_state *chunk = NULL;
        CHECK(mc_world_store_chunk_at(f->store, 0, &chunk, NULL) == MC_WORLD_STORAGE_OK &&
              mc_world_store_retire_chunk(f->store, chunk, NULL) == MC_WORLD_STORAGE_OK);
    }
    CHECK(mc_math_classes_release(&math, NULL) == MC_MATH_CLASS_OK && teardown(f));
    free(before);
    free(after);
    free(o);
    free(f);
    return true;
}

int main(int argc, char **argv) {
    if (argc != 4 || CD(argv[2]) != 0 || !mc_math_trig_init(&trig))
        return 2;
    FILE *input = fopen(argv[3], "rb");
    if (input == NULL)
        return 2;
    for (int32_t profile = 0; profile < 27; ++profile) {
        char line[512];
        int32_t n[13];
        if (fgets(line, sizeof(line), input) == NULL)
            return 2;
        int values;
#ifdef _MSC_VER
        values = sscanf_s(line, "%d %d %d %d %d %d %d %d %d %d %d %d %d", &n[0], &n[1], &n[2],
                          &n[3], &n[4], &n[5], &n[6], &n[7], &n[8], &n[9], &n[10], &n[11], &n[12]);
#else
        values = sscanf(line, "%d %d %d %d %d %d %d %d %d %d %d %d %d", &n[0], &n[1], &n[2], &n[3],
                        &n[4], &n[5], &n[6], &n[7], &n[8], &n[9], &n[10], &n[11], &n[12]);
#endif
        if (values != 13 || n[0] != profile || !bow_profile(argv[1], n))
            return 1;
    }
    if (fgetc(input) != EOF || ferror(input) || fclose(input) != 0 || ferror(stdout))
        return 1;
    printf("Bow native: %zu checks;27 profiles;28 calls\n", checks);
    return 0;
}
