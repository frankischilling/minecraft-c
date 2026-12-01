#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS
#endif
/* Actual owner factories; earlier picking main and World cases are not run. */
#define MC_PICKING_BODY_MAIN_NAME mc_submit_cpu_picking_fixture_main
int mc_submit_cpu_picking_fixture_main(int argc, char **argv);
#include "test_picking.c"
#undef main

#include "client/render_engine/internal.h"
#include "client/render_engine/lighting.h"
#include "client/world/source_terrain_internal.h"
#include "entity/entity_internal.h"

enum { CAPACITY = 16 };

static bool list_new(mc_client_render_global *n, mc_client_render_list **out,
                     mc_client_render_global_error *error) {
    *out = mc_render_global_allocate(n, sizeof(**out), (mc_client_graphics_site){0}, error);
    return *out != NULL;
}

static int identity(mc_client_source_dk *const *actors, size_t count, const void *value) {
    if (value == NULL)
        return 0;
    for (size_t i = 0; i < count; ++i)
        if (value == actors[i])
            return (int)i + 1;
    return -1;
}

static bool run(picking_fixture *f, const char *path) {
    FILE *input = fopen(path, "r");
    CHECK(input != NULL);
    unsigned int seen = 0;
    for (;;) {
        unsigned int index;
        char name[64];
        int32_t cursor, distance, old_distance, pass;
        int app_present, settings_present, count, length, queued;
        const int parsed =
            fscanf(input, "%u%63s%" SCNd32 "%d%d%" SCNd32 "%" SCNd32 "%" SCNd32 "%d%d%d", &index,
                   name, &cursor, &app_present, &settings_present, &distance, &old_distance, &pass,
                   &count, &length, &queued);
        if (parsed == EOF)
            break;
        CHECK(parsed == 11 && index == seen++ && count >= 0 && count <= CAPACITY && length >= -1 &&
              length <= CAPACITY && queued >= -1 && queued <= CAPACITY);
        mc_client_render_engine_class_state classes_before, classes_after;
        mc_math_class_state math_before, math_after;
        CHECK(mc_client_render_engine_classes_inspect(f->graphics, &classes_before));
        CHECK(mc_math_classes_state(f->math, &math_before, NULL) == MC_MATH_CLASS_OK);
        mc_client_render_global *n = NULL;
        mc_client_render_global_error error = {0};
        CHECK(mc_client_render_global_allocate(f->graphics, NULL, &n, &error) ==
              MC_CLIENT_RENDER_GLOBAL_OK);
        mc_client_source_dk *actors[CAPACITY] = {0};
        for (int i = 0; i < count; ++i) {
            int dirty;
            CHECK(fscanf(input, "%d", &dirty) == 1);
            actors[i] = mc_source_dk_allocate(n, &error);
            CHECK(actors[i] != NULL && actors[i]->fields.p == NULL);
            actors[i]->fields.u = dirty != 0;
        }
        mc_client_source_dk **array = NULL;
        if (length >= 0) {
            array =
                mc_render_global_allocate(n, (size_t)(length == 0 ? 1 : length) * sizeof(*array),
                                          (mc_client_graphics_site){0}, &error);
            CHECK(array != NULL);
        }
        for (int i = 0; i < length; ++i) {
            int id;
            CHECK(fscanf(input, "%d", &id) == 1 && id >= 0 && id <= count);
            array[i] = id == 0 ? NULL : actors[id - 1];
        }
        mc_client_render_list *queue = NULL;
        if (queued >= 0)
            CHECK(list_new(n, &queue, &error));
        for (int i = 0; i < queued; ++i) {
            int id;
            CHECK(fscanf(input, "%d", &id) == 1 && id >= 0 && id <= count);
            CHECK(mc_render_global_pointer_append(n, queue, id == 0 ? NULL : actors[id - 1],
                                                  (mc_client_graphics_site){0}, &error));
        }
        mc_game_settings *settings = NULL;
        if (settings_present) {
            CHECK(mc_game_settings_create_defaults(NULL, &settings, NULL) == MC_GAME_SETTINGS_OK);
            mc_game_settings_state fields;
            CHECK(mc_game_settings_read_state(settings, &fields));
            fields.values.render_distance = distance;
            fields.values.fancy_graphics = true;
            CHECK(mc_game_settings_set_values(settings, &fields.values, NULL) ==
                  MC_GAME_SETTINGS_OK);
        }
        f->app->settings = settings;
        n->fields.t = app_present ? f->app : NULL;
        n->fields.o = array;
        n->o_length = length < 0 ? 0 : (size_t)length;
        n->fields.m = queue;
        n->fields.R = cursor;
        n->fields.H = old_distance;
        n->fields.M = 11;
        n->fields.N = 22;
        n->fields.O = 33;
        n->fields.P = 44;
        n->fields.Q = 55;
        mc_client_render_global_submit_call *call = NULL;
        const mc_client_render_global_status status =
            mc_client_render_global_submit_begin(n, NULL, pass, .5, f->math, &call, &error);
        CHECK(call != NULL && status != MC_CLIENT_RENDER_GLOBAL_OK && !error.native_policy &&
              n->submit_call == call && !n->active && n->holds == 2);
        mc_client_render_global_submit_state state;
        CHECK(mc_client_render_global_submit_inspect(call, &state) && !state.active &&
              !state.returned && !state.retiring && state.failure != NULL &&
              state.cleanup != NULL && state.failure != &error && state.failure->status == status &&
              !state.failure->source_returned && state.owner == n && state.camera == NULL &&
              state.batch_camera == NULL && state.math == f->math && state.frames != NULL &&
              state.frame_count >= 1 &&
              state.failure->source_pc == (unsigned int)state.frames[0].pc &&
              strcmp(state.failure->source_class, "n") == 0 &&
              strcmp(state.failure->source_method, "a") == 0 &&
              strcmp(state.failure->source_descriptor, "(Lls;ID)I") == 0 && n->fields.m == queue &&
              n->fields.o == array);
        const char *exception = status == MC_CLIENT_RENDER_GLOBAL_SOURCE_ARITHMETIC ? "ARITH"
                                : status == MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX    ? "AIOOBE"
                                                                                    : "NPE";
        CHECK(status == MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE ||
              status == MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX ||
              status == MC_CLIENT_RENDER_GLOBAL_SOURCE_ARITHMETIC);
        if (strcmp(name, "rebuild_old_dk_null_passes") == 0)
            CHECK(state.rebuild != NULL && state.rebuild->rebuild_pc == 54 &&
                  !state.rebuild->rebuild_returned && state.frame_count == 4 &&
                  state.frames[1].pc == 54 && state.frames[2].pc == 1 && state.frames[3].pc == 13);
        else
            CHECK(state.rebuild == NULL && state.frame_count == 1);
        mc_client_lighting_state lighting;
        CHECK(mc_client_lighting_inspect(f->graphics, &lighting) &&
              lighting.phase == MC_CLIENT_RENDER_ENGINE_RAW);
        printf("SUBMIT %u %s %s %" PRId32 " ", index, name, exception, n->fields.R);
        if (queue == NULL)
            putchar('N');
        else if (queue->count == 0)
            putchar('-');
        else
            for (size_t i = 0; i < queue->count; ++i) {
                const int id = identity(actors, (size_t)count, queue->entries[i]);
                CHECK(id >= 0);
                printf("%s%d", i == 0 ? "" : ",", id);
            }
        printf(" %" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 " %zu ",
               n->fields.M, n->fields.N, n->fields.O, n->fields.P, n->fields.Q, n->fields.H,
               state.dirty_polls);
        for (size_t i = 0; i < state.frame_count; ++i) {
            const mc_client_graphics_site *frame = &state.frames[i];
            CHECK(frame->class_name != NULL && frame->method != NULL && frame->descriptor != NULL);
            printf("%s%s.%s%s@%" PRId32, i == 0 ? "" : ">", frame->class_name, frame->method,
                   frame->descriptor, frame->pc);
        }
        putchar('\n');
        const mc_client_render_global_error frozen = *state.failure;
        mc_client_render_global_submit_call *other = NULL;
        mc_client_render_global_error busy;
        const int32_t r_before = n->fields.R;
        CHECK(mc_client_render_global_submit_begin(n, NULL, pass, .5, f->math, &other, &busy) ==
                  MC_CLIENT_RENDER_GLOBAL_BUSY &&
              other == NULL && n->fields.R == r_before);
        mc_client_render_global *attempt = n;
        CHECK(mc_client_render_global_retire(&attempt, &busy) == MC_CLIENT_RENDER_GLOBAL_BUSY &&
              attempt == n && n->holds == 2 && memcmp(state.failure, &frozen, sizeof(frozen)) == 0);
        CHECK(mc_client_render_global_submit_retire(&call, &error) == MC_CLIENT_RENDER_GLOBAL_OK &&
              call == NULL && n->submit_call == NULL && n->holds == 1);
        CHECK(mc_client_render_global_submit_retire(&call, &error) == MC_CLIENT_RENDER_GLOBAL_OK);
        CHECK(mc_math_classes_state(f->math, &math_after, NULL) == MC_MATH_CLASS_OK &&
              math_after.holds == math_before.holds);
        CHECK(mc_client_render_global_retire(&n, &error) == MC_CLIENT_RENDER_GLOBAL_OK &&
              n == NULL);
        CHECK(mc_client_render_engine_classes_inspect(f->graphics, &classes_after) &&
              classes_after.native_holds == classes_before.native_holds);
        f->app->settings = NULL;
        CHECK(mc_game_settings_retire(&settings, NULL) == MC_GAME_SETTINGS_OK);
    }
    CHECK(seen == 12 && fclose(input) == 0);
    return true;
}

static bool dirty_queue_polls(picking_fixture *f) {
    mc_client_render_global *n = NULL;
    mc_client_render_global_error error = {0};
    CHECK(mc_client_render_global_allocate(f->graphics, NULL, &n, &error) ==
          MC_CLIENT_RENDER_GLOBAL_OK);
    mc_client_source_dk actors[6] = {0};
    mc_client_source_dk *spatial[5];
    for (size_t i = 0; i < 5; ++i) {
        actors[i].owner = n;
        actors[i].fields.u = true;
        spatial[i] = &actors[i];
    }
    void *entries[16] = {0};
    for (size_t i = 0; i < 13; ++i)
        entries[i] = &actors[5];
    entries[0] = &actors[0];
    entries[7] = &actors[1];
    entries[12] = &actors[2];
    mc_client_render_list queue = {.entries = entries, .count = 13, .capacity = 16};
    n->fields.o = spatial;
    n->o_length = 5;
    n->fields.m = &queue;

    mc_client_render_global_submit_call *call = NULL;
    mc_client_render_global_submit_state state;
    n->fields.R = INT32_MAX;
    CHECK(mc_client_render_global_submit_begin(n, NULL, 0, 0, NULL, &call, &error) ==
          MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX);
    CHECK(mc_client_render_global_submit_inspect(call, &state) && state.dirty_polls == 1 &&
          state.queued_chunks == 0 && n->fields.R == -3 && error.source_pc == 34 &&
          queue.count == 13 && queue.mod_count == 0);
    CHECK(mc_client_render_global_submit_retire(&call, &error) == MC_CLIENT_RENDER_GLOBAL_OK);

    n->fields.R = 0;
    CHECK(mc_client_render_global_submit_begin(n, NULL, 0, 0, NULL, &call, &error) ==
          MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE);
    CHECK(mc_client_render_global_submit_inspect(call, &state) && state.dirty_polls == 10 &&
          state.queued_chunks == 2 && n->fields.R == 0 && error.source_pc == 81 &&
          queue.count == 15 && queue.mod_count == 2 && entries[13] == &actors[3] &&
          entries[14] == &actors[4]);
    CHECK(mc_client_render_global_submit_retire(&call, &error) == MC_CLIENT_RENDER_GLOBAL_OK);

    n->fields.o = NULL;
    n->fields.m = NULL;
    n->o_length = 0;
    CHECK(mc_client_render_global_retire(&n, &error) == MC_CLIENT_RENDER_GLOBAL_OK);
    return true;
}

static bool dirty_range_marking(void) {
    mc_client_render_global owner = {0};
    mc_client_source_dk actors[4] = {0};
    mc_client_source_dk *spatial[] = {&actors[0], &actors[1], &actors[2], &actors[3]};
    void *entries[4] = {0};
    mc_client_render_list queue = {.entries = entries, .capacity = 4};
    mc_client_render_global_error error;
    owner.fields.p = 2;
    owner.fields.q = 1;
    owner.fields.r = 2;
    owner.fields.o = spatial;
    owner.o_length = 4;
    owner.fields.m = &queue;
    for (size_t i = 0; i < 4; ++i)
        actors[i].owner = &owner;
    CHECK(mc_render_global_mark_range(&owner, -16, 7, -16, 16, 7, 16, &error) ==
              MC_CLIENT_RENDER_GLOBAL_OK &&
          error.source_returned && queue.count == 4 && queue.mod_count == 4 &&
          entries[0] == &actors[0] && entries[1] == &actors[2] && entries[2] == &actors[1] &&
          entries[3] == &actors[3]);

    queue.count = 0;
    for (size_t i = 0; i < 4; ++i)
        actors[i].fields.u = false;
    spatial[3] = NULL;
    CHECK(mc_render_global_mark_range(&owner, -16, 7, -16, 16, 7, 16, &error) ==
              MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE &&
          error.source_pc == 184 && !error.source_returned && queue.count == 3 &&
          queue.mod_count == 7 && entries[0] == &actors[0] && entries[1] == &actors[2] &&
          entries[2] == &actors[1] && !actors[3].fields.u);

    owner.fields.p = INT32_MAX;
    owner.fields.r = 4;
    CHECK(mc_render_global_mark_cell(&owner, 2, 7, 40, &error) ==
              MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY &&
          error.source_pc == 179 && error.parent.pc == 19 && queue.count == 3);
    return true;
}

static bool dirty_range_ownership(void) {
    mc_client_render_global owner = {0}, foreign = {0};
    mc_client_source_dk actors[] = {
        {.owner = &owner},
        {.owner = &foreign, .source_pc = 37, .last_store_pc = 53},
        {.owner = &owner, .source_pc = 91, .last_store_pc = 92},
    };
    mc_client_source_dk *spatial[] = {&actors[0], &actors[1], &actors[2]};
    void *entries[3] = {0};
    mc_client_render_list queue = {.entries = entries, .capacity = 3, .mod_count = 11};
    mc_client_render_global_error error;
    owner.fields.p = 3;
    owner.fields.q = owner.fields.r = 1;
    owner.fields.o = spatial;
    owner.o_length = 3;
    owner.fields.m = &queue;

    CHECK(mc_render_global_mark_range(&owner, 1, 7, 1, 46, 7, 1, &error) ==
              MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT &&
          error.source_pc == 184 && error.native_policy && !error.source_returned &&
          queue.count == 1 && queue.mod_count == 12 && entries[0] == &actors[0] &&
          entries[1] == NULL && entries[2] == NULL && actors[0].fields.u && !actors[1].fields.u &&
          actors[1].owner == &foreign && actors[1].source_pc == 37 &&
          actors[1].last_store_pc == 53 && !actors[2].fields.u && actors[2].source_pc == 91 &&
          actors[2].last_store_pc == 92);

    /* An already-dirty foreign entry must still fail before the range continues. */
    actors[1].fields.u = true;
    CHECK(mc_render_global_mark_range(&owner, 1, 7, 1, 46, 7, 1, &error) ==
              MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT &&
          error.source_pc == 184 && error.native_policy && !error.source_returned &&
          queue.count == 1 && queue.mod_count == 12 && entries[1] == NULL && actors[1].fields.u &&
          actors[1].source_pc == 37 && actors[1].last_store_pc == 53 && !actors[2].fields.u &&
          actors[2].source_pc == 91 && actors[2].last_store_pc == 92);

    actors[1].owner = NULL;
    CHECK(mc_render_global_mark_cell(&owner, 20, 7, 1, &error) ==
              MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT &&
          error.source_pc == 184 && error.native_policy && !error.source_returned &&
          queue.count == 1 && queue.mod_count == 12 && actors[1].owner == NULL &&
          actors[1].source_pc == 37 && actors[1].last_store_pc == 53);
    return true;
}

static bool subset_selection(void) {
    mc_client_render_global owner = {0};
    bool empty[2] = {true, true}, populated[2] = {false, false};
    mc_client_source_dk actors[4] = {
        {.owner = &owner, .fields = {.p = empty}},
        {.owner = &owner, .fields = {.p = populated}},
        {.owner = &owner, .fields = {.o = true, .p = populated}},
        {.owner = &owner, .fields = {.o = true, .p = populated, .x = true, .C = 7}},
    };
    mc_client_source_dk *sorted[] = {&actors[0], &actors[1], &actors[2], &actors[3]};
    void *entries[4] = {0};
    mc_client_render_list selected = {.entries = entries, .capacity = 4, .mod_count = UINT32_MAX};
    owner.fields.n = sorted;
    owner.fields.S = &selected;
    owner.fields.w = true;
    owner.n_length = 4;
    for (int32_t pass = 0; pass < 2; ++pass) {
        const uint32_t modifications = selected.mod_count;
        owner.fields.M = owner.fields.N = owner.fields.O = owner.fields.P = owner.fields.Q = 0;
        mc_client_render_global_submit_call call = {.state = {.owner = &owner, .pass = pass}};
        int32_t result = -1;
        CHECK(!mc_terrain_subset(&call, 0, 5, 0, &result));
        CHECK(call.failure.status == MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX &&
              call.failure.source_pc == (pass == 0 ? 41u : 138u) && call.state.index == 4 &&
              call.state.selected_chunks == 1 && selected.count == 1 && entries[0] == &actors[3] &&
              selected.mod_count == modifications + 2u && actors[3].source_pc == 24 &&
              result == -1);
        CHECK(owner.fields.M == (pass == 0 ? 5 : 0) && owner.fields.N == (pass == 0 ? 1 : 0) &&
              owner.fields.O == (pass == 0 ? 1 : 0) && owner.fields.P == (pass == 0 ? 1 : 0) &&
              owner.fields.Q == (pass == 0 ? 1 : 0));
    }

    actors[3].fields.C = INT32_MAX;
    actors[3].source_pc = 0;
    const uint32_t modifications_before_wrap = selected.mod_count;
    mc_client_render_global_submit_call negative_id = {.state = {.owner = &owner, .pass = 1}};
    int32_t negative_result = -1;
    CHECK(!mc_terrain_subset(&negative_id, 0, 5, 0, &negative_result));
    CHECK(negative_id.failure.status == MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX &&
          negative_id.failure.source_pc == 138 && negative_id.state.index == 4 &&
          negative_id.state.selected_chunks == 0 && actors[3].source_pc == 24 &&
          selected.count == 0 && selected.mod_count == modifications_before_wrap + 1u &&
          negative_result == -1);
    actors[3].fields.C = 7;

    owner.fields.M = owner.fields.N = owner.fields.O = owner.fields.P = owner.fields.Q = INT32_MAX;
    mc_client_render_global_submit_call wrap = {.state = {.owner = &owner}};
    int32_t retained_result = -1;
    CHECK(!mc_terrain_subset(&wrap, 0, 5, 0, &retained_result));
    CHECK(owner.fields.M == INT32_MIN + 4 && owner.fields.N == INT32_MIN &&
          owner.fields.O == INT32_MIN && owner.fields.P == INT32_MIN &&
          owner.fields.Q == INT32_MIN && wrap.state.last_store_pc == 32 &&
          wrap.failure.source_pc == 41 &&
          wrap.failure.status == MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX && selected.count == 1 &&
          entries[0] == &actors[3] && retained_result == -1);

    mc_client_render_global foreign = {0};
    actors[3].owner = &foreign;
    owner.fields.M = owner.fields.N = owner.fields.O = owner.fields.P = owner.fields.Q = 0;
    mc_client_render_global_submit_call wrong_owner = {.state = {.owner = &owner}};
    CHECK(!mc_terrain_subset(&wrong_owner, 0, 4, 0, &retained_result));
    CHECK(wrong_owner.failure.status == MC_CLIENT_RENDER_GLOBAL_INVALID_ARGUMENT &&
          wrong_owner.failure.native_policy && wrong_owner.failure.source_pc == 41 &&
          wrong_owner.state.last_store_pc == 32 && wrong_owner.state.index == 3 &&
          owner.fields.M == 4 && owner.fields.N == 1 && owner.fields.O == 1 &&
          owner.fields.P == 0 && owner.fields.Q == 1 && selected.count == 0 &&
          retained_result == -1);

    actors[0].fields.p = NULL;
    for (int32_t pass = 0; pass < 2; ++pass) {
        const uint32_t modifications = selected.mod_count;
        owner.fields.M = 0;
        mc_client_render_global_submit_call call = {.state = {.owner = &owner, .pass = pass}};
        int32_t result = -1;
        CHECK(!mc_terrain_subset(&call, 0, 1, 0, &result));
        CHECK(call.failure.status == MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE &&
              call.failure.source_pc == (pass == 0 ? 46u : 143u) && call.state.index == 0 &&
              owner.fields.M == (pass == 0 ? 1 : 0) && selected.count == 0 &&
              selected.mod_count == modifications + 1u && entries[0] == NULL && result == -1);
    }
    return true;
}

static bool subset_span_controls(void) {
    mc_client_render_global owner = {0};
    bool empty[2] = {true, true};
    mc_client_source_dk actor = {.owner = &owner, .fields = {.p = empty}};
    mc_client_source_dk *sorted[] = {&actor, &actor, &actor, &actor};
    mc_client_source_dk *null_slot[] = {NULL};

    const struct {
        mc_client_source_dk **array;
        size_t length;
        int32_t start, end, pass;
        mc_client_render_global_status status;
        const char *operation;
        unsigned int pc;
        int32_t index, visited, empties;
        bool native;
    } cases[] = {
        {NULL, 4, 0, 1, 0, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE, "actual N ChunkRenderer array",
         41, 0, 1, 0, false},
        {sorted, (size_t)INT32_MAX + 1u, 0, 1, 0, MC_CLIENT_RENDER_GLOBAL_LIMIT,
         "N ChunkRenderer native array extent", 41, 0, 1, 0, true},
        {sorted, 4, -1, 1, 0, MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX,
         "actual N ChunkRenderer array index", 41, -1, 1, 0, false},
        {sorted, 4, 0, 5, 0, MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX,
         "actual N ChunkRenderer array index", 41, 4, 5, 4, false},
        /* These spans never reach a sorted-array access. */
        {NULL, (size_t)INT32_MAX + 1u, 2, 1, 0, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE,
         "actual N batching App.i receiver", 228, 91, 0, 0, false},
        {NULL, (size_t)INT32_MAX + 1u, 0, 0, 0, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE,
         "actual N batching App.i receiver", 228, 91, 0, 0, false},
        {null_slot, 1, 0, 1, 0, MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE,
         "actual ChunkRenderer receiver", 42, 0, 1, 0, false},
        {sorted, 4, 0, 1, -1, MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX, "actual DK pass array index",
         143, 0, 1, 0, false},
        {sorted, 4, 0, 1, 2, MC_CLIENT_RENDER_GLOBAL_SOURCE_INDEX, "actual DK pass array index",
         143, 0, 1, 0, false},
    };

    for (size_t sample = 0; sample < sizeof(cases) / sizeof(cases[0]); ++sample) {
        void *entries[] = {&actor};
        mc_client_render_list selected = {
            .entries = entries, .count = 1, .capacity = 1, .mod_count = UINT32_MAX};
        owner.fields.n = cases[sample].array;
        owner.n_length = cases[sample].length;
        owner.fields.S = &selected;
        owner.fields.M = owner.fields.N = owner.fields.O = owner.fields.P = owner.fields.Q = 0;
        mc_client_render_global_submit_call call = {
            .state = {
                .owner = &owner, .pass = cases[sample].pass, .index = 91, .last_store_pc = 92}};
        int32_t result = -1;
        CHECK(!mc_terrain_subset(&call, cases[sample].start, cases[sample].end, 0, &result));
        const mc_client_render_global_error *error = &call.failure;
        const bool statistics = cases[sample].pass == 0;
        CHECK(error->status == cases[sample].status && error->operation != NULL &&
              strcmp(error->operation, cases[sample].operation) == 0 &&
              error->native_policy == cases[sample].native &&
              strcmp(error->source_class, "n") == 0 && strcmp(error->source_method, "a") == 0 &&
              strcmp(error->source_descriptor, "(IIID)I") == 0 &&
              error->source_pc == cases[sample].pc && !error->source_returned &&
              error->enclosing_pc == 0 && error->parent.class_name == NULL &&
              error->ancestor.class_name == NULL && error->child.class_name == NULL &&
              error->graphics.status == MC_CLIENT_GRAPHICS_OK);
        CHECK(call.depth == 1 && strcmp(call.frames[0].class_name, "n") == 0 &&
              strcmp(call.frames[0].method, "a") == 0 &&
              strcmp(call.frames[0].descriptor, "(IIID)I") == 0 &&
              call.frames[0].pc == (int32_t)cases[sample].pc &&
              call.state.source_pc == cases[sample].pc && call.state.index == cases[sample].index &&
              call.state.last_store_pc == (statistics && cases[sample].visited != 0 ? 32u : 92u) &&
              call.state.subsets == 1 && call.state.selected_chunks == 0 && result == -1);
        CHECK(owner.fields.M == (statistics ? cases[sample].visited : 0) &&
              owner.fields.Q == (statistics ? cases[sample].empties : 0) && owner.fields.N == 0 &&
              owner.fields.O == 0 && owner.fields.P == 0 && selected.count == 0 &&
              selected.mod_count == 0 && entries[0] == NULL && owner.arena.head == NULL &&
              owner.arena.bytes == 0 && owner.arena.allocations == 0);
    }

    /* A later append refuses growth after retaining the first selected entry. */
    bool populated[2] = {false, false};
    actor.fields.p = populated;
    actor.fields.o = true;
    actor.fields.C = 7;
    void *retained[] = {&actor};
    mc_client_render_list selected = {
        .entries = retained, .count = 1, .capacity = 1, .mod_count = UINT32_MAX};
    owner.fields.n = sorted;
    owner.n_length = 4;
    owner.fields.S = &selected;
    owner.fields.M = owner.fields.N = owner.fields.O = owner.fields.P = owner.fields.Q = 0;
    mc_client_render_global_submit_call call = {.state = {.owner = &owner}};
    int32_t result = -1;
    CHECK(!mc_terrain_subset(&call, 0, 2, 0, &result));
    CHECK(call.failure.status == MC_CLIENT_RENDER_GLOBAL_LIMIT && call.failure.native_policy &&
          strcmp(call.failure.operation, "graphics native constructor limit") == 0 &&
          strcmp(call.failure.source_class, "n") == 0 &&
          strcmp(call.failure.source_method, "a") == 0 &&
          strcmp(call.failure.source_descriptor, "(IIID)I") == 0 && call.failure.source_pc == 209 &&
          call.failure.graphics.status == MC_CLIENT_GRAPHICS_LIMIT &&
          strcmp(call.failure.graphics.site.class_name, "n") == 0 &&
          strcmp(call.failure.graphics.site.method, "a") == 0 &&
          strcmp(call.failure.graphics.site.descriptor, "(IIID)I") == 0 &&
          call.failure.graphics.site.pc == 209 && call.failure.child.pc == 209 && call.depth == 1 &&
          call.frames[0].pc == 209 && call.state.source_pc == 209 &&
          call.state.last_store_pc == 129 && call.state.index == 1 &&
          call.state.selected_chunks == 1 && owner.fields.M == 2 && owner.fields.P == 2 &&
          owner.fields.N == 0 && owner.fields.O == 0 && owner.fields.Q == 0 &&
          selected.count == 1 && selected.capacity == 1 && selected.mod_count == 2 &&
          retained[0] == &actor && actor.source_pc == 24 && result == -1 &&
          owner.arena.head == NULL && owner.arena.bytes == 0 && owner.arena.allocations == 0);
    return true;
}

static bool live_camera_distance(mc_entity_classes *classes) {
    mc_entity *camera = NULL;
    CHECK(mc_minecart_entity_allocate(classes, &camera, NULL) == MC_ENTITY_OK);
    mc_entity_base_fields *fields = mc_entity_runtime_fields(camera);
    fields->x = 9.5;
    fields->y = -1.5;
    fields->z = 12.0;
    mc_client_source_dk section = {.fields = {.q = 8, .r = -4, .s = 16}};
    mc_client_render_global_submit_call call = {.state = {.camera = camera}};
    CHECK(mc_terrain_push(&call, "n", "a", "(Lls;ID)I"));
    float distance = -1.0f;
    CHECK(mc_terrain_distance(&call, &section, 581, &distance) && distance == 24.5f &&
          call.depth == 1 && call.frames[0].pc == 581 && call.state.source_pc == 50 &&
          call.failure.entity.status == MC_ENTITY_OK);

    fields->x = 8.0;
    fields->y = -4.0;
    fields->z = 18.25;
    CHECK(mc_terrain_distance(&call, &section, 581, &distance) && distance == 5.0625f &&
          call.depth == 1 && camera->holds == 1);

    call.state.camera = NULL;
    CHECK(!mc_terrain_distance(&call, &section, 581, &distance) && distance == 5.0625f &&
          call.failure.status == MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE && call.depth == 2 &&
          call.frames[0].pc == 581 && call.frames[1].pc == 1);
    mc_entity_release(camera);
    return true;
}

int main(int argc, char **argv) {
    if (argc != 3)
        return 2;
    picking_fixture *f = calloc(1, sizeof(*f));
    if (f == NULL || !picking_open(f, argv[1]))
        return 1;
    f->app->registry = f->base.registry;
    f->app->entities = f->base.entities;
    f->app->source_math_classes = f->math;
    if (!run(f, argv[2]) || !dirty_queue_polls(f) || !dirty_range_marking() ||
        !dirty_range_ownership() || !subset_selection() || !subset_span_controls() ||
        !live_camera_distance(f->base.entities) || !picking_close(f))
        return 1;
    free(f);
    printf("Source submission CPU: %u checks; 12 pre-U prefixes\n", checks);
    return 0;
}
