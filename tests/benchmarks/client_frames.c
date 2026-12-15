/* Opt-in Windows frame benchmark. Actual normal frames run outside fixture
 * observers; setup never exports the provider/cache fields. The runner authors
 * the saved camera pose before loading and keeps ordinary simulation active. */
int mc_perf_unused_auto_main(int, char **);
#define MC_WORKBENCH_AUTO_CLOSE_FIXTURE_MAIN mc_perf_unused_auto_main
#include "../client/gameplay/test_workbench_auto_close.c"
#undef MC_WORKBENCH_AUTO_CLOSE_FIXTURE_MAIN
#include "client/display/sdk_update.h"
#include "client/render/blocks/internal.h"
#include "client/runtime/world_tick.h"
#include "client/world/source_chunk_compile_internal.h"
#include <windows.h>

enum {
    PERF_ROWS = 200000,
    PERF_FPS_ROWS = 64,
    PERF_FPS_UNITS = 96,
    PERF_DEFAULT_WARMUP_SECONDS = 2,
    PERF_MAX_WARMUP_SECONDS = 90,
    PERF_DEFAULT_SECONDS = 10,
    PERF_MAX_FORWARD_SECONDS = 90
};

typedef struct perf_row {
    int64_t begin, end, run137, run203, run387, render_clock;
    uint64_t frame, ticks, world_ticks, draws, flags;
    uintptr_t foreground;
    DWORD foreground_pid;
    int32_t timer_ticks, tick_returns, screen;
    unsigned int valid;
    bool returned, source_focus, render_clock_stored, render_returned;
} perf_row;

typedef struct perf_fps {
    int64_t at;
    uint64_t frame;
    uint16_t units[PERF_FPS_UNITS];
    size_t length;
    bool truncated;
} perf_fps;

typedef struct perf_camera {
    uint64_t x, y, z;
    uint32_t yaw, pitch;
} perf_camera;

static bool SDLCALL perf_stationary_mouse(void *userdata, SDL_Event *event) {
    const SDL_WindowID canvas = *(const SDL_WindowID *)userdata;
    return event->type != SDL_EVENT_MOUSE_MOTION || event->motion.windowID != canvas ||
           (event->motion.xrel == 0.0f && event->motion.yrel == 0.0f);
}

static bool SDLCALL perf_fixed_input(void *userdata, SDL_Event *event) {
    (void)userdata;
    switch (event->type) {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
        case SDL_EVENT_TEXT_INPUT:
        case SDL_EVENT_MOUSE_MOTION:
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
        case SDL_EVENT_MOUSE_WHEEL:
            return false;
        default:
            return true;
    }
}

static uint64_t perf_ft(FILETIME x) {
    return (uint64_t)x.dwLowDateTime | ((uint64_t)x.dwHighDateTime << 32);
}

static bool perf_qpc(int64_t *out) {
    LARGE_INTEGER sample;
    if (!QueryPerformanceCounter(&sample))
        return false;
    *out = sample.QuadPart;
    return true;
}

static bool perf_read_camera(const fixture *f, perf_camera *pose) {
    if (f->app->h == NULL)
        return false;
    const mc_entity_base_fields *p = &f->app->h->base;
    memcpy(&pose->x, &p->x, sizeof(pose->x));
    memcpy(&pose->y, &p->y, sizeof(pose->y));
    memcpy(&pose->z, &p->z, sizeof(pose->z));
    memcpy(&pose->yaw, &p->yaw, sizeof(pose->yaw));
    memcpy(&pose->pitch, &p->aT, sizeof(pose->pitch));
    return true;
}

static bool perf_camera_matches(const fixture *f, const perf_camera *expected, bool moving) {
    perf_camera actual;
    return perf_read_camera(f, &actual) && actual.yaw == expected->yaw &&
           actual.pitch == expected->pitch &&
           (moving ||
            (actual.x == expected->x && actual.y == expected->y && actual.z == expected->z));
}

static bool perf_forward_key(SDL_Window *window, bool down) {
    SDL_Event event = {0};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.windowID = SDL_GetWindowID(window);
    event.key.scancode = SDL_SCANCODE_W;
    event.key.key = SDL_GetKeyFromScancode(SDL_SCANCODE_W, SDL_KMOD_NONE, true);
    event.key.down = down;
    /* Queue only this authored input. The filter keeps rejecting desktop input. */
    return SDL_PeepEvents(&event, 1, SDL_ADDEVENT, SDL_EVENT_FIRST, SDL_EVENT_LAST) == 1;
}

/* The saved Rotation is authored on disk for both candidates. Take passive
 * scalar readings so the observer cannot repair a changed camera. */
static void perf_pose(const perf_camera *pose, const char *stage) {
    printf("PERF_POSE stage=%s x=%016" PRIx64 " y=%016" PRIx64 " z=%016" PRIx64 " yaw=%08" PRIx32
           " pitch=%08" PRIx32 "\n",
           stage, pose->x, pose->y, pose->z, pose->yaw, pose->pitch);
}

/* Copy completed-loop counters and live World time outside the timed section.
 * Returned World coordinators alone do not prove unpaused simulation work. */
static void perf_work(fixture *f, const char *stage) {
    const mc_world_runtime *world = f->app->active_world;
    int64_t time = 0;
    const bool present = world != NULL && world->fields.x != NULL &&
                         mc_world_info_time_get(world->fields.x, &time) == MC_WORLD_INFO_OK;
    printf("PERF_WORK stage=%s present=%d main-ticks=%" PRIu64 " world-ticks=%" PRIu64
           " world-draws=%" PRIu64 " world-time=%" PRId64 " paused=%d random-calls=%" PRIu64
           " random-samples=%" PRIu64 " display-calls=%" PRIu64 " display-samples=%" PRIu64
           " display-random=%" PRIu64 "\n",
           stage, (int)present, f->state.ticks, f->state.world_tick_returns, f->state.world_draws,
           time, (int)atomic_load(&f->app->o), f->state.random_chunk_calls,
           f->state.random_chunk_samples, f->state.random_display_calls,
           f->state.random_display_samples, f->state.random_display_random_calls);
}

static const char *perf_known(const char *text) {
    return text == NULL ? "unknown" : text;
}

static void perf_chunk_frontier(const mc_client_world_frame_state *frame) {
    if (frame == NULL || frame->failure == NULL || frame->failure->update == NULL)
        return;
    const mc_client_render_global_error *update = frame->failure->update;
    fprintf(stderr, "PERF_FRONTIER_DETAIL Render update %s.%s%s:%u status=%d\n",
            perf_known(update->source_class), perf_known(update->source_method),
            perf_known(update->source_descriptor), update->source_pc, (int)update->status);
    const mc_client_chunk_compile_state *compile =
        frame->update == NULL ? NULL : frame->update->compilation;
    if (compile == NULL || compile->returned || compile->failure == NULL)
        return;
    const mc_client_render_global_error *chunk = compile->failure;
    fprintf(stderr,
            "PERF_FRONTIER_DETAIL Chunk compile %s.%s%s:%u pass=%" PRId32 " block=%" PRId32
            " x=%" PRId32 " y=%" PRId32 " z=%" PRId32 "\n",
            perf_known(chunk->source_class), perf_known(chunk->source_method),
            perf_known(chunk->source_descriptor), chunk->source_pc, compile->pass,
            compile->block_id, compile->x, compile->y, compile->z);
    if (compile->render_blocks == NULL || !compile->render_blocks->failed)
        return;
    const mc_client_render_global_error *block = &compile->render_blocks->failure;
    fprintf(stderr, "PERF_FRONTIER_DETAIL Block renderer %s.%s%s:%u %s\n",
            perf_known(block->source_class), perf_known(block->source_method),
            perf_known(block->source_descriptor), block->source_pc, perf_known(block->operation));
    if (block->child.class_name != NULL)
        fprintf(stderr, "PERF_FRONTIER_DETAIL Render child %s.%s%s:%" PRId32 "\n",
                block->child.class_name, perf_known(block->child.method),
                perf_known(block->child.descriptor), block->child.pc);
}

static void perf_frontier(const mc_client_menu_loop_state *state, const char *stage) {
    fprintf(stderr, "PERF_FRONTIER %s.%s:%" PRId64 " %s (stage=%s)\n",
            perf_known(state->source_class), perf_known(state->source_method), state->source_pc,
            perf_known(state->operation), stage);
    perf_chunk_frontier(state->world_frame);
    const mc_client_world_tick *tick = state->world_tick;
    if (tick == NULL || !tick->failed || !tick->entities_entered || tick->entities_returned)
        return;
    const mc_world_entity_tick_error *error = &tick->entities;
    const char *operation;
    int status, child;
    switch (error->child) {
        case MC_WORLD_ENTITY_TICK_CHILD_MOB:
            operation = error->child_error.mob.operation;
            status = (int)error->child_error.mob.status;
            child = (int)error->child_error.mob.child;
            break;
        case MC_WORLD_ENTITY_TICK_CHILD_PLAYER:
            operation = error->child_error.player.operation;
            status = (int)error->child_error.player.status;
            child = (int)error->child_error.player.child;
            break;
        case MC_WORLD_ENTITY_TICK_CHILD_ITEM:
            operation = error->child_error.item.operation;
            status = (int)error->child_error.item.status;
            child = (int)error->child_error.item.child;
            break;
        case MC_WORLD_ENTITY_TICK_CHILD_FALLING_SAND:
            operation = error->child_error.falling.operation;
            status = (int)error->child_error.falling.status;
            child = (int)error->child_error.falling.child;
            break;
        default:
            return;
    }
    fprintf(stderr,
            "PERF_FRONTIER_DETAIL Entity %s.%s world-pc=%u status=%d child=%d loaded-index=%" PRId32
            " %s\n",
            perf_known(error->virtual_class), perf_known(error->virtual_method), error->bytecode,
            status, child, error->loaded_index, perf_known(operation));
    if (error->child == MC_WORLD_ENTITY_TICK_CHILD_MOB) {
        const mc_mob_tick_error *mob = &error->child_error.mob;
        fprintf(stderr, "PERF_FRONTIER_DETAIL Mob site %s.%s:%u\n",
                perf_known(mob->site.class_name), perf_known(mob->site.method), mob->site.pc);
        if (mob->child_site.class_name != NULL)
            fprintf(stderr, "PERF_FRONTIER_DETAIL Mob child %s.%s%s:%u\n",
                    mob->child_site.class_name, perf_known(mob->child_site.method),
                    perf_known(mob->child_site.descriptor), mob->child_site.pc);
    }
}

/* No raw Chunk/provider/cache binding occurs on this setup path. Existing
 * selected-world helpers are used only for real SDK selection/focus/input.
 * reload_capture_epoch is scalar/identity inspection, not a binding export. */
static int perf_cache_receipt(fixture *f, const char *stage) {
    const mc_world_runtime *world = f->app->active_world;
    if (world == NULL) {
        printf("PERF_CACHE stage=%s present=0\n", stage);
        return 0;
    }
    mc_chunk_provider_cache_observation c;
    CHECK(mc_chunk_provider_cache_observe(world->fields.v, &c));
    if (SDL_getenv("MC_BENCHMARK_GENERATE_TERRAIN") != NULL) {
        /* Only the central 17x17 Chunks exist on disk in this workload.
         * Read the live map at checkpoints outside the measured frames. */
        const mc_chunk_cache *cache = world->lifecycle.cache;
        CHECK(cache != NULL && cache->count == c.map_count);
        size_t outside = 0;
        for (size_t i = 0; i < cache->count; ++i) {
            const mc_chunk_state *chunk = cache->entries[i].chunk;
            CHECK(chunk != NULL);
            if (!chunk->blank && (chunk->x < -8 || chunk->x > 8 || chunk->z < -8 || chunk->z > 8))
                ++outside;
        }
        printf("PERF_GENERATED stage=%s outside-save=%zu\n", stage, outside);
    }
    printf("PERF_CACHE stage=%s present=1 owned=%d map-count=%zu insertion-count=%zu "
           "index-capacity=%zu index-bytes=%zu mutation-depth=%zu direct-bytes=%zu "
           "hits=%" PRIu64 " misses=%" PRIu64 " generic-gets=%" PRIu64 " raw-exports=%" PRIu64
           " rebuilds=%" PRIu64 "\n",
           stage, (int)c.owned, c.map_count, c.insertion_count, c.index_capacity, c.index_bytes,
           c.mutation_depth, c.direct_bytes, c.hits, c.misses, c.generic_gets, c.raw_exports,
           c.rebuilds);
    CHECK(c.owned && c.raw_exports == 0 && c.mutation_depth == 0);
    return 0;
}

static int perf_terrain_receipt(const mc_world_runtime *world, const char *stage) {
    CHECK(world != NULL);
    const mc_chunk_cache *cache = world->lifecycle.cache;
    CHECK(cache != NULL && cache->entries != NULL && cache->count > 0 &&
          cache->count <= cache->capacity);
    printf("PERF_TERRAIN stage=%s loads=%" PRIu64 " generations=%" PRIu64 " keys=", stage,
           world->chunk_load_attempts, world->chunk_generation_attempts);
    for (size_t i = 0; i < cache->count; ++i)
        printf("%s%" PRId32, i == 0 ? "" : ",", cache->entries[i].key);
    putchar('\n');
    return 0;
}

static int perf_resume(fixture *f) {
    mc_client_source_da *recovered[4] = {0};
    size_t focus_pauses = 0, eligible;
    int64_t world_time;
    /* NULL chooses the existing passive cache eligibility observer; it does
     * not export raw fields or create/re-enable an index. Genuine Pause ID4
     * and ungrabbed-world Mouse acquisition remain the source operations. */
    CHECK(save_title_resume(f, f->app->active_world, NULL, recovered, &focus_pauses, &eligible,
                            &world_time) == 0);
    return 0;
}

static int perf_choose(fixture *f) {
    CHECK(perf_cache_receipt(f, "before-selection") == 0);
    mc_client_source_rq *rq = NULL;
    CHECK(f->app->r != NULL && f->app->r->kind == MC_CLIENT_SCREEN_MAIN_MENU &&
          open_selection(f, f->app->r, &rq) == 0 && release_mouse(f, rq) == 0);
    int32_t index = -1;
    for (size_t i = 0; i < mc_client_save_list_size(rq->fields.n); ++i)
        if (filename_is(mc_client_save_list_at(rq->fields.n, i), "alpha")) {
            CHECK(index == -1);
            index = (int32_t)i;
        }
    CHECK(index >= 0);
    const mc_client_world_list_fields *list = &rq->fields.o->fields;
    const int32_t y = list->h + 4 - mc_java_float_to_i32(list->m) + index * 36 + 8;
    CHECK(push_mouse(f, &rq->base, rq->base.fields.c / 2, y, true) == 0 && transfer(f) == 0);
    const uint64_t selection_deadline = SDL_GetTicks() + 5000;
    while (rq->fields.m != index && SDL_GetTicks() < selection_deadline)
        CHECK(frame(f) == 0);
    CHECK(rq->fields.m == index && release_mouse(f, rq) == 0 &&
          push_button(f, &rq->base, 1, true) == 0 && push_button(f, &rq->base, 1, false) == 0 &&
          transfer(f) == 0);
    /* The mining observer requires held Dirt. This scene starts with an
     * authored Pickaxe and uses the ordinary source frame/focus path instead. */
    const uint64_t deadline = SDL_GetTicks() + 180000;
    for (size_t frames = 0; frames < 180 && SDL_GetTicks() < deadline; ++frames) {
        CHECK(save_title_focus(f) == 0 && frame(f) == 0);
        if (f->app->active_world == NULL)
            continue;
        CHECK(perf_cache_receipt(f, "first-loaded") == 0);
        if (f->app->r != NULL || !f->app->N)
            CHECK(perf_resume(f) == 0);
        reload_epoch observed;
        CHECK(reload_capture_epoch(f, &observed) == 0);
        return 0;
    }
    return 1;
}

static int perf_world_ready(fixture *f) {
    const uint64_t deadline = SDL_GetTicks() + 15000;
    while (SDL_GetTicks() < deadline) {
        CHECK(inventory_frame(f) == 0);
        if (f->app->r != NULL || !f->app->N) {
            CHECK(perf_resume(f) == 0);
            continue;
        }
        const mc_client_render_global_entities_state *entities =
            f->state.world_frame == NULL ? NULL : f->state.world_frame->entities;
        if (entities == NULL || entities->delayed || !entities->th_returned)
            continue;
        mc_client_manager_state manager;
        CHECK(f->app->render_classes != NULL &&
              mc_client_render_manager_inspect(f->app->render_classes->th, &manager));
        const bool ready =
            manager.source_views_available && manager.phase == MC_CLIENT_MANAGER_READY &&
            manager.a != NULL && manager.a == manager.candidate && manager.last_frame_pc >= 0 &&
            manager.fields.e == f->app->render_engine && manager.fields.g == f->app->active_world &&
            manager.fields.h == f->app->i && manager.fields.k == f->app->settings &&
            manager.fields.p == f->app->font_renderer && f->app->r == NULL;
        if (!ready)
            fprintf(stderr,
                    "Automatic-close warm owner views%d phase%d engine%d world%d camera%d "
                    "settings%d font%d screen%d\n",
                    (int)manager.source_views_available, (int)manager.phase,
                    manager.fields.e == f->app->render_engine,
                    manager.fields.g == f->app->active_world, manager.fields.h == f->app->i,
                    manager.fields.k == f->app->settings, manager.fields.p == f->app->font_renderer,
                    f->app->r == NULL ? -1 : (int)f->app->r->kind);
        CHECK(ready);
        puts(
            "WORKBENCH_WORLD_READY source-N-TH-frame=1 engine-camera-settings=1 no-field-repair=1");
        return 0;
    }
    return 1;
}

static bool perf_gameplay_frame(const perf_row *row) {
    return (row->flags & SDL_WINDOW_INPUT_FOCUS) &&
           !(row->flags & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)) && row->source_focus &&
           row->screen == -1;
}

static void perf_traversal_stop(const perf_row *row, uint64_t ticks_before) {
    const char *reason = row->screen == MC_CLIENT_SCREEN_DEATH ? "death-screen"
                         : row->screen != -1                   ? "opened-screen"
                                                               : "lost-focus";
    fprintf(stderr,
            "PERF_TRAVERSAL_STOP reason=%s world-tick=%" PRIu64 " screen=%" PRId32
            " source-focus=%d\n",
            reason, row->world_ticks - ticks_before, row->screen, (int)row->source_focus);
}

static int perf_run(fixture *f, int warmup_seconds, int forward_seconds) {
    uint32_t frame_id = 0, canvas_id = 0;
    const bool setup = mc_client_menu_loop_create(f->bootstrap, &f->loop) &&
                       mc_client_menu_loop_inspect(f->loop, &f->state) &&
                       repeat_statistics_controls(f, true) == 0 && save_title_focus(f) == 0 &&
                       ticks(f, 2) == 0 &&
                       save_title_host(f, "perf-open", false, &frame_id, &canvas_id) == 0 &&
                       perf_choose(f) == 0 && perf_world_ready(f) == 0;
    if (!setup && f->loop != NULL && mc_client_menu_loop_inspect(f->loop, &f->state) &&
        f->state.failed)
        perf_frontier(&f->state, "setup");
    CHECK(setup);
    /* Keep window focus and close events live. This filter belongs to the observer. */
    SDL_SetEventFilter(perf_fixed_input, NULL);
    CHECK(perf_cache_receipt(f, "setup-returned") == 0);
    mc_game_settings_state settings;
    CHECK(mc_game_settings_read_state(f->app->settings, &settings));
    const mc_client_display_info *gpu = mc_client_display_info_get(f->app->display);
    CHECK(gpu != NULL);
    printf("PERF_GPU_VENDOR %s\nPERF_GPU_RENDERER %s\nPERF_GPU_VERSION %s\n", gpu->vendor,
           gpu->renderer, gpu->version);
    printf("PERF_CONTEXT major=%d minor=%d profile=%d swap-zero=%d width=%d height=%d "
           "view-distance=%d performance-mode=%d input-policy=%s\n",
           gpu->gl_major, gpu->gl_minor, gpu->profile, (int)gpu->swap_interval_zero, f->app->d,
           f->app->e, settings.values.render_distance, settings.values.performance_mode,
           forward_seconds == 0 ? "fixed-input" : "authored-forward");
    CHECK((settings.values.render_distance == 0 || settings.values.render_distance == 3) &&
          f->app->r == NULL && f->app->N);
    perf_camera pose;
    CHECK(perf_read_camera(f, &pose));
    perf_pose(&pose, "pre-warmup");
    perf_row *rows = calloc(PERF_ROWS, sizeof(*rows));
    perf_fps *fps = calloc(PERF_FPS_ROWS, sizeof(*fps));
    LARGE_INTEGER frequency;
    CHECK(rows != NULL && fps != NULL && QueryPerformanceFrequency(&frequency) &&
          frequency.QuadPart > 0 && frequency.QuadPart <= INT64_MAX / PERF_MAX_WARMUP_SECONDS &&
          frequency.QuadPart <= INT64_MAX / PERF_MAX_FORWARD_SECONDS);
    /* Fault in observation storage before warmup, not on sampled frames. */
    for (size_t i = 0; i < PERF_ROWS * sizeof(*rows); i += 4096)
        ((volatile unsigned char *)rows)[i] = 0;
    const int64_t hz = frequency.QuadPart;
    SDL_Window *window = mc_client_display_window(f->app->display);
    size_t count = 0, fps_count = 0;
    uint64_t warm_frames = 0;
    bool healthy = true, capacity = false, interrupted = false;
    int64_t start, end;
    CHECK(perf_qpc(&start));
    end = start;
    /* Natural warmup, no Source timing input, observer, screenshot or repair. */
    while (end - start < warmup_seconds * hz) {
        if (!mc_client_menu_loop_frame(f->loop)) {
            healthy = false;
            break;
        }
        ++warm_frames;
        CHECK(perf_qpc(&end));
    }
    const int64_t warmup_qpc = end - start;
    if (!healthy && mc_client_menu_loop_inspect(f->loop, &f->state))
        perf_frontier(&f->state, "warmup");
    CHECK(healthy && mc_client_menu_loop_inspect(f->loop, &f->state));
    CHECK(perf_cache_receipt(f, "warmup-returned") == 0);
    const bool observe_terrain = SDL_getenv("MC_BENCHMARK_EXPECT_SETTLED_TERRAIN") != NULL;
    const mc_world_runtime *const timed_world = f->app->active_world;
    if (observe_terrain)
        CHECK(perf_terrain_receipt(timed_world, "warmup-returned") == 0);
    CHECK(perf_read_camera(f, &pose));
    perf_pose(&pose, "timed-entry");
    const uint64_t ticks_before = f->state.world_tick_returns;
    perf_work(f, "timed-entry");
    FILETIME pc0, pe0, pk0, pu0, pc1, pe1, pk1, pu1;
    FILETIME si0, sk0, su0, si1, sk1, su1;
    SYSTEM_INFO processor_info;
    GetSystemInfo(&processor_info);
    CHECK(GetProcessTimes(GetCurrentProcess(), &pc0, &pe0, &pk0, &pu0));
    CHECK(GetSystemTimes(&si0, &sk0, &su0));
    const bool moving = forward_seconds != 0;
    const int seconds = moving ? forward_seconds : PERF_DEFAULT_SECONDS;
    const bool initially_in_water = moving && f->app->h->base.bx;
    bool in_water = initially_in_water;
    size_t water_frames = 0, water_entries = 0, water_exits = 0;
    uint64_t first_water_tick = 0, first_exit_tick = 0;
    CHECK(!moving || perf_forward_key(window, true));
    CHECK(perf_qpc(&start));
    end = start;
    uintptr_t last_fps = 0;
    size_t pose_invalid = 0;
    /* TIMED SECTION: QPC, actual normal frame, shallow scalar observations.
     * No assertions, prints, captures, filesystem checks or fixture callbacks.
     * Inherent Source diagnostics/autosaves/sound/pacing remain ordinary work. */
    while (end - start < seconds * hz && count < PERF_ROWS) {
        perf_row *r = &rows[count];
        if (!perf_qpc(&r->begin)) {
            healthy = false;
            break;
        }
        r->returned = mc_client_menu_loop_frame(f->loop);
        if (!perf_qpc(&r->end)) {
            healthy = false;
            break;
        }
        end = r->end;
        mc_client_menu_loop_state state;
        if (!mc_client_menu_loop_inspect(f->loop, &state)) {
            healthy = false;
            break;
        }
        r->frame = state.frames;
        r->ticks = state.ticks;
        r->world_ticks = state.world_tick_returns;
        r->draws = state.world_draws;
        r->run137 = state.clocks.run_137;
        r->run203 = state.clocks.run_203;
        r->run387 = state.clocks.run_387;
        r->render_clock = state.render_clock;
        r->render_clock_stored = state.render_clock_stored;
        r->render_returned = state.render_returned;
        r->timer_ticks = state.clocks.timer_ticks;
        r->tick_returns = state.clocks.tick_returns;
        r->valid = (state.clocks.run_137_read ? 1u : 0u) | (state.clocks.run_203_read ? 2u : 0u) |
                   (state.clocks.run_387_read ? 4u : 0u);
        r->flags = (uint64_t)SDL_GetWindowFlags(window);
        r->foreground = (uintptr_t)GetForegroundWindow();
        (void)GetWindowThreadProcessId((HWND)r->foreground, &r->foreground_pid);
        r->source_focus = f->app->N;
        r->screen = f->app->r == NULL ? -1 : (int32_t)f->app->r->kind;
        if (!perf_camera_matches(f, &pose, moving))
            ++pose_invalid;
        if (moving && r->returned && f->app->h != NULL) {
            const bool wet = f->app->h->base.bx;
            if (wet)
                ++water_frames;
            if (wet && !in_water) {
                if (water_entries == 0)
                    first_water_tick = r->world_ticks - ticks_before;
                ++water_entries;
            } else if (!wet && in_water) {
                if (water_exits == 0)
                    first_exit_tick = r->world_ticks - ticks_before;
                ++water_exits;
            }
            in_water = wet;
        }
        const uintptr_t current_fps = (uintptr_t)f->app->K;
        if (current_fps != last_fps && fps_count < PERF_FPS_ROWS) {
            mc_player_string_view text;
            if (mc_player_string_read(f->app->K, &text)) {
                perf_fps *v = &fps[fps_count++];
                v->at = r->end;
                v->frame = r->frame;
                v->truncated = text.length > PERF_FPS_UNITS;
                v->length = text.length < PERF_FPS_UNITS ? text.length : PERF_FPS_UNITS;
                memcpy(v->units, text.units, v->length * sizeof(*v->units));
            }
            last_fps = current_fps;
        }
        ++count;
        if (!r->returned || state.failed || !state.running) {
            healthy = false;
            break;
        }
        if (moving && !perf_gameplay_frame(r)) {
            interrupted = true;
            break;
        }
    }
    /* END TIMED SECTION. Final inspection/disk/provenance work is external. */
    if (!healthy && mc_client_menu_loop_inspect(f->loop, &f->state))
        perf_frontier(&f->state, "timed");
    CHECK(GetSystemTimes(&si1, &sk1, &su1));
    capacity = count == PERF_ROWS && end - start < seconds * hz;
    CHECK(GetProcessTimes(GetCurrentProcess(), &pc1, &pe1, &pk1, &pu1));
    const bool key_released = !moving || (perf_forward_key(window, false) && gameplay_poll(f) == 0);
    if (interrupted)
        perf_traversal_stop(&rows[count - 1], ticks_before);
    if (moving)
        printf("PERF_TRAVERSAL seconds=%d initially-wet=%d key-released=%d water-frames=%zu "
               "water-entries=%zu first-water-tick=%" PRIu64
               " water-exits=%zu first-exit-tick=%" PRIu64 "\n",
               seconds, (int)initially_in_water, (int)key_released, water_frames, water_entries,
               first_water_tick, water_exits, first_exit_tick);
    CHECK(perf_cache_receipt(f, "timed-returned") == 0);
    if (observe_terrain) {
        CHECK(f->app->active_world == timed_world);
        CHECK(perf_terrain_receipt(timed_world, "timed-returned") == 0);
    }
    perf_camera final_pose;
    CHECK(perf_read_camera(f, &final_pose));
    perf_pose(&final_pose, "timed-returned");
    CHECK(save_title_host(f, "perf-timed-returned", false, &frame_id, &canvas_id) == 0);
    CHECK(mc_client_menu_loop_inspect(f->loop, &f->state));
    perf_work(f, "timed-returned");
    printf("PERF_HOST_LOAD idle-100ns=%" PRIu64 " kernel-100ns=%" PRIu64 " user-100ns=%" PRIu64
           " processors=%lu\n",
           perf_ft(si1) - perf_ft(si0), perf_ft(sk1) - perf_ft(sk0), perf_ft(su1) - perf_ft(su0),
           (unsigned long)processor_info.dwNumberOfProcessors);
    size_t focus_invalid = 0;
    for (size_t i = 0; i < count; ++i)
        if (!perf_gameplay_frame(&rows[i]))
            ++focus_invalid;
    printf(
        "PERF_RESULT row-version=2 qpc-hz=%" PRId64 " start=%" PRId64 " end=%" PRId64
        " warmup-seconds=%d warmup-qpc=%" PRId64 " warmup-frames=%" PRIu64
        " frames=%zu world-ticks=%" PRIu64
        " healthy=%d capacity=%d focus-invalid=%zu pose-invalid=%zu process-kernel-100ns=%" PRIu64
        " process-user-100ns=%" PRIu64 "\n",
        hz, start, end, warmup_seconds, warmup_qpc, warm_frames, count,
        f->state.world_tick_returns - ticks_before, (int)healthy, (int)capacity, focus_invalid,
        pose_invalid, perf_ft(pk1) - perf_ft(pk0), perf_ft(pu1) - perf_ft(pu0));
    for (size_t i = 0; i < count; ++i) {
        const perf_row *r = &rows[i];
        if (i == 0 || r->foreground != rows[i - 1].foreground)
            printf("PERF_FOREGROUND frame=%" PRIu64 " hwnd=%" PRIuPTR " pid=%lu own-pid=%lu\n",
                   r->frame, r->foreground, (unsigned long)r->foreground_pid,
                   (unsigned long)GetCurrentProcessId());
        printf("PERF_ROW %" PRIu64 ",%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64 ",%" PRId64
               ",%d,%d,%u,%" PRIu64 ",%d,%d,%d,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRId64
               ",%d,%d\n",
               r->frame, r->begin, r->end, r->run137, r->run203, r->run387, r->timer_ticks,
               r->tick_returns, r->valid, r->flags, (int)r->source_focus, r->screen,
               (int)r->returned, r->ticks, r->world_ticks, r->draws, r->render_clock,
               (int)r->render_clock_stored, (int)r->render_returned);
    }
    for (size_t i = 0; i < fps_count; ++i) {
        printf("PERF_SOURCE_FPS at=%" PRId64 " frame=%" PRIu64 " truncated=%d words=", fps[i].at,
               fps[i].frame, (int)fps[i].truncated);
        for (size_t j = 0; j < fps[i].length; ++j)
            printf("%04x", (unsigned)fps[i].units[j]);
        putchar('\n');
    }
    free(fps);
    free(rows);
    fflush(stdout);
    return healthy && !capacity && focus_invalid == 0 && pose_invalid == 0 && key_released &&
                   count > 0
               ? 0
               : 1;
}

static int perf_quit(fixture *f, uint32_t frame_id) {
    /* Actual Frame.windowClosing -> Source J=false, not an Escape/save/pose.
     * Also reached after a failed warmup/measurement, without a repair. */
    SDL_Event event = {0};
    event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    event.window.windowID = frame_id;
    CHECK(SDL_PushEvent(&event));
    mc_client_sdk_update_error update;
    for (unsigned int i = 0; i < 100 && atomic_load(&f->app->J); ++i) {
        CHECK(
            mc_client_sdk_display_process_messages(mc_client_display_update_owner(f->app->display),
                                                   &update) == MC_CLIENT_SDK_UPDATE_OK);
        SDL_Delay(2);
    }
    CHECK(!atomic_load(&f->app->J));
    CHECK(mc_client_menu_loop_inspect(f->loop, &f->state));
    if (!f->state.failed)
        CHECK(mc_client_menu_loop_frame(f->loop));
    return 0;
}

int main(int argc, char **argv) {
    CHECK(argc == 3 && SDL_getenv("MC_WORLD_SELECTION_MONITOR_BOUNDS") != NULL);
    long warmup_seconds = PERF_DEFAULT_WARMUP_SECONDS;
    const char *warmup_option = SDL_getenv("MC_BENCHMARK_WARMUP_SECONDS");
    if (warmup_option != NULL) {
        char *end;
        warmup_seconds = strtol(warmup_option, &end, 10);
        CHECK(end != warmup_option && *end == '\0' &&
              warmup_seconds >= PERF_DEFAULT_WARMUP_SECONDS &&
              warmup_seconds <= PERF_MAX_WARMUP_SECONDS);
    }
    long forward_seconds = 0;
    const char *forward_option = SDL_getenv("MC_BENCHMARK_FORWARD_SECONDS");
    if (forward_option != NULL) {
        char *end;
        forward_seconds = strtol(forward_option, &end, 10);
        CHECK(end != forward_option && *end == '\0' && forward_seconds >= PERF_DEFAULT_SECONDS &&
              forward_seconds <= PERF_MAX_FORWARD_SECONDS);
    }
    fixture *f = calloc(1, sizeof(*f));
    workbench = calloc(1, sizeof(*workbench));
    automatic = calloc(1, sizeof(*automatic));
    CHECK(f != NULL && workbench != NULL && automatic != NULL);
    automatic->mode = "performance";
    mining_fixture = f;
    workbench->mining.directory = argv[2];
    const mc_client_application_options options = {.assets = argv[1],
                                                   .username = "Selection control",
                                                   .width = 854,
                                                   .height = 480,
                                                   .hidden = false};
    CHECK(mc_client_bootstrap_open_standalone(&options, &f->bootstrap) == MC_CLIENT_BOOTSTRAP_OK);
    f->app = mc_client_bootstrap_app(f->bootstrap);
    mc_client_frame_state host;
    CHECK(f->app != NULL &&
          mc_client_source_frame_inspect(mc_client_bootstrap_frame(f->bootstrap), &host) &&
          host.frame_window != NULL && host.canvas_window != NULL);
    const uint32_t frame_id = SDL_GetWindowID(host.frame_window);
    SDL_WindowID canvas_id = SDL_GetWindowID(host.canvas_window);
    int result = 1;
    if (!SDL_GetEventFilter(NULL, NULL)) {
        SDL_SetEventFilter(perf_stationary_mouse, &canvas_id);
        /* A nonzero delta for this Canvas must never reach the SDK queue. */
        SDL_Event probe = {0};
        probe.type = SDL_EVENT_MOUSE_MOTION;
        probe.motion.windowID = canvas_id;
        probe.motion.xrel = 1.0f;
        if (!SDL_PushEvent(&probe))
            result = perf_run(f, (int)warmup_seconds, (int)forward_seconds);
        SDL_SetEventFilter(NULL, NULL);
    }
    if (perf_quit(f, frame_id) != 0)
        result = 1;
    mining_extra_before_frame = NULL;
    mining_extra_after_frame = NULL;
    if (!mc_client_menu_loop_terminal_retire(&f->loop))
        result = 1;
    mc_client_bootstrap_status closed = MC_CLIENT_BOOTSTRAP_BUSY;
    const uint64_t deadline = SDL_GetTicks() + 35000;
    do {
        closed = mc_client_bootstrap_close(&f->bootstrap);
        if (closed == MC_CLIENT_BOOTSTRAP_BUSY)
            SDL_Delay(1);
    } while (closed == MC_CLIENT_BOOTSTRAP_BUSY && SDL_GetTicks() < deadline);
    const bool cleaned = closed == MC_CLIENT_BOOTSTRAP_OK && f->bootstrap == NULL &&
                         f->loop == NULL && SDL_GetWindowFromID(frame_id) == NULL &&
                         SDL_GetWindowFromID(canvas_id) == NULL;
    printf("PERF_FINISH cleanup=%d\n", (int)cleaned);
    if (cleaned) {
        free(automatic);
        free(workbench);
        free(f);
    }
    return cleaned ? result : 1;
}
