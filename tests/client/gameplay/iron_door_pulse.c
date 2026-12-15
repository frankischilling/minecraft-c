/* One picked SDK Button press; normal Timer/World scheduled release, save and
 * reselect. All authored cells and Player input exist before bootstrap. */
#define MC_BED_PLACEMENT_ENTRY mc_iron_pulse_included_bed_main
#include "test_bed_placement.c"
#undef MC_BED_PLACEMENT_ENTRY
#include "mc/world/info/info.h"
#include "mc/world/runtime/random_tick.h"
#include "mc/world/schedule/membership.h"
#include "mc/world/schedule/ordered.h"
#include "world/runtime/presence_internal.h"

typedef struct iron_pulse_work {
    mc_world_runtime *world;
    mc_entity *player;
    mc_scheduled_tick *record;
    int64_t due, before, pressed, released, random_time;
    fixture *active;
    bool sampling_powered, random_released, observer_failed, powered_frame;
} iron_pulse_work;

static iron_pulse_work *iron_pulse;

static int pulse_monitor(fixture *f) {
    mc_client_frame_state host;
    CHECK(mc_client_source_frame_inspect(mc_client_bootstrap_frame(f->bootstrap), &host));
    SDL_Window *windows[] = {host.frame_window, host.canvas_window};
    int x, y, width, height;
    const char *bounds = SDL_getenv("SDL_DISPLAY_USABLE_BOUNDS");
    CHECK(bounds != NULL && sscanf(bounds, "%d,%d,%d,%d", &x, &y, &width, &height) == 4 &&
          width > 0 && height > 0);
    for (size_t i = 0; i < 2; ++i) {
        int wx, wy, ww, wh;
        SDL_Rect physical;
        CHECK(windows[i] != NULL && SDL_GetWindowPosition(windows[i], &wx, &wy) &&
              SDL_GetWindowSize(windows[i], &ww, &wh) &&
              SDL_GetDisplayBounds(SDL_GetDisplayForWindow(windows[i]), &physical) && wx >= x &&
              wy >= y && wx + ww <= x + width && wy + wh <= y + height && wx >= physical.x &&
              wy >= physical.y && wx + ww <= physical.x + physical.w &&
              wy + wh <= physical.y + physical.h);
        printf("IRON_PULSE_MONITOR window=%s x=%d y=%d width=%d height=%d target=%s\n",
               i == 0 ? "frame" : "canvas", wx, wy, ww, wh, bounds);
    }
    return 0;
}

static int pulse_inventory(fixture *f) {
    mc_local_player_snapshot player;
    mc_inventory_player_state inventory;
    CHECK(mc_local_player_get_snapshot(f->app->h, &player) == MC_ENTITY_OK &&
          player.living.Y == 20 && !player.player.u && player.player.private_a == 0 &&
          player.player.private_b == NULL && player.player.v == NULL &&
          mc_inventory_player_read_state(player.player.c, &inventory) && inventory.selected == 0);
    for (int32_t i = 0; i < 40; ++i) {
        const mc_item_stack *stack = NULL;
        CHECK(mc_inventory_player_borrow(player.player.c, i, &stack, NULL) == MC_INVENTORY_OK &&
              stack == NULL);
    }
    return 0;
}

static int pulse_cells(fixture *f, bool powered) {
    mc_chunk_state *chunk = bed_chunk(f);
    CHECK(chunk != NULL);
    const int32_t cells[][5] = {{8, 63, 8, 1, 0},
                                {8, 64, 8, 71, powered ? 5 : 1},
                                {8, 65, 8, 71, powered ? 13 : 9},
                                {9, 64, 8, 5, 0},
                                {10, 64, 8, 77, powered ? 9 : 1}};
    for (size_t i = 0; i < sizeof(cells) / sizeof(*cells); ++i) {
        const int32_t *c = cells[i];
        const size_t index = ((size_t)c[0] << 11u) | ((size_t)c[2] << 7u) | (size_t)c[1];
        const int32_t id = chunk->data->blocks[index];
        const int32_t meta = (chunk->data->metadata[index >> 1u] >> ((index & 1u) * 4u)) & 15;
        if (id != c[3] || meta != c[4])
            fprintf(stderr,
                    "IRON_PULSE_CELL_FAILURE phase=%s cell=%d,%d,%d actual=%d:%d "
                    "expected=%d:%d\n",
                    bed_scene->phase, c[0], c[1], c[2], id, meta, c[3], c[4]);
        CHECK(id == c[3] && meta == c[4]);
    }
    return 0;
}

static int pulse_time(fixture *f, int64_t *time) {
    CHECK(mc_world_info_time_get(f->app->active_world->fields.x, time) == MC_WORLD_INFO_OK);
    return 0;
}

static int pulse_schedule(fixture *f, bool pending, bool first) {
    const mc_scheduled_tick *ordered[2], *members[2];
    size_t en = 0, fn = 0;
    const mc_scheduled_ordered_status es =
        mc_scheduled_ordered_snapshot(f->app->active_world->fields.E, ordered, 2, &en);
    const mc_scheduled_membership_status fs =
        mc_scheduled_membership_snapshot(f->app->active_world->fields.F, members, 2, &fn);
    if (es != MC_SCHEDULED_ORDERED_OK || fs != MC_SCHEDULED_MEMBERSHIP_OK ||
        en != (pending ? 1u : 0u) || fn != en) {
        int64_t time = 0;
        int32_t ordered_size = -1, member_size = -1;
        bool loaded = false;
        mc_world_presence_error presence = {0};
        mc_world_runtime *world = f->app->active_world;
        (void)mc_world_info_time_get(world->fields.x, &time);
        (void)mc_scheduled_ordered_size(world->fields.E, &ordered_size);
        (void)mc_scheduled_membership_size(world->fields.F, &member_size);
        CHECK(mc_world_runtime_call_enter(world, NULL) == MC_WORLD_STORAGE_OK);
        const mc_world_storage_status ps =
            mc_world_runtime_region_present_held(world, 2, 56, 0, 18, 72, 16, &loaded, &presence);
        mc_world_runtime_call_leave(world);
        fprintf(stderr,
                "IRON_PULSE_SCHEDULE_FAILURE phase=%s pending=%d first=%d time=%" PRId64
                " before=%" PRId64 " pressed=%" PRId64 " E=%d/%d/%zu F=%d/%d/%zu "
                "presence=%d/%d chunks=%zu\n",
                bed_scene->phase, (int)pending, (int)first, time, iron_pulse->before,
                iron_pulse->pressed, (int)es, ordered_size, en, (int)fs, member_size, fn, (int)ps,
                (int)loaded, mc_world_store_chunk_count(world->fields.w));
    }
    CHECK(es == MC_SCHEDULED_ORDERED_OK && fs == MC_SCHEDULED_MEMBERSHIP_OK &&
          en == (pending ? 1u : 0u) && fn == en);
    if (pending) {
        mc_scheduled_tick_fields fields;
        CHECK(ordered[0] == members[0] &&
              mc_scheduled_tick_fields_get(ordered[0], &fields) == MC_SCHEDULED_TICK_OK &&
              fields.x == 10 && fields.y == 64 && fields.z == 8 && fields.block == 77);
        if (first) {
            CHECK(iron_pulse->record == NULL &&
                  mc_scheduled_tick_retain((mc_scheduled_tick *)ordered[0]) ==
                      MC_SCHEDULED_TICK_OK);
            iron_pulse->record = (mc_scheduled_tick *)ordered[0];
            iron_pulse->due = fields.due_time;
        } else
            CHECK(ordered[0] == iron_pulse->record && fields.due_time == iron_pulse->due);
    }
    return 0;
}

/* Observe the actual random Block callback in the test build. A powered Button
 * may release here before the scheduled record is removed by the World. */
void mc_test_world_random_block_tick(const mc_world_random_tick_state *, bool);

void mc_test_world_random_block_tick(const mc_world_random_tick_state *tick, bool returned) {
    iron_pulse_work *work = iron_pulse;
    if (work == NULL || work->active == NULL || work->random_released ||
        tick->world != work->active->app->active_world || tick->block_id != 77 || tick->x != 10 ||
        tick->y != 64 || tick->z != 8)
        return;
    fixture *f = work->active;
    if (!returned) {
        mc_chunk_state *chunk = bed_chunk(f);
        const size_t index = (10u << 11u) | (8u << 7u) | 64u;
        work->sampling_powered = chunk != NULL && (chunk->data->metadata[index >> 1] & 15) == 9;
        if (work->sampling_powered)
            work->observer_failed |=
                pulse_cells(f, true) != 0 || pulse_schedule(f, true, work->record == NULL) != 0;
    } else if (work->sampling_powered) {
        work->observer_failed |=
            pulse_cells(f, false) != 0 || pulse_schedule(f, true, false) != 0 ||
            pulse_time(f, &work->random_time) != 0 || work->random_time < work->due - 20 ||
            work->random_time >= work->due;
        work->sampling_powered = false;
        work->random_released = true;
    }
}

static int pulse_picture(fixture *f, const char *phase) {
    char name[128], path[8192];
    snprintf(name, sizeof(name), "iron-pulse-%s.png", phase);
    CHECK(bed_path(name, path) == 0 && capture(f, path) == 0);
    return 0;
}

/* A returned frame is required; elapsed time alone never supplies success. */
static int pulse_draw(fixture *f, const char *phase, bool powered) {
    bed_scene->phase = phase;
    const uint64_t limit = SDL_GetTicks() + 10000;
    do {
        const mc_client_world_frame_state *draw = f->state.world_frame;
        const mc_client_gui_ingame_draw_state *hud = f->state.hud;
        if (draw != NULL && draw->returned && draw->terrain_returned && draw->updates_returned &&
            draw->source_pc == 1013 && draw->terrain_count > 0 && hud != NULL && hud->returned &&
            hud->hotbar_returned && hud->slots_returned && hud->health == 20 &&
            hud->selected == 0 && hud->item_slots == 0 && hud->empty_slots == 9) {
            if (powered) {
                powered = !iron_pulse->random_released;
                iron_pulse->powered_frame = powered;
            }
            CHECK(!iron_pulse->observer_failed && pulse_cells(f, powered) == 0 &&
                  pulse_inventory(f) == 0 && pulse_picture(f, phase) == 0);
            printf("IRON_PULSE_FRAME phase=%s source-pc=1013 terrain=1 HUD=1 health=20 "
                   "selected=0 empty-slots=9 button=%d lower=%d upper=%d\n",
                   phase, powered ? 9 : 1, powered ? 5 : 1, powered ? 13 : 9);
            return 0;
        }
        CHECK(bed_frame(f) == 0 && repeat_focus_state(f, phase) == 0);
    } while (SDL_GetTicks() < limit && SDL_GetTicks() < bed_scene->deadline);
    return 1;
}

static int pulse_press(fixture *f) {
    bed_scene->phase = "press";
    mc_entity_hit_result_view hit;
    mc_entity_hit_kind_class_view kinds;
    CHECK(bed_recent(f, f->state.ticks, 1) == 0 && repeat_focus_state(f, "press") == 0 &&
          f->app->y != NULL && mc_entity_hit_result_inspect(f->app->y, &hit) == MC_ENTITY_HIT_OK &&
          mc_entity_hit_kind_class_inspect(f->app->entities, &kinds) == MC_ENTITY_HIT_OK);
    if (hit.fields.a != kinds.a || hit.fields.b != 10 || hit.fields.c != 64 || hit.fields.d != 8 ||
        hit.fields.e != 5)
        fprintf(stderr, "IRON_PULSE_HIT_FAILURE actual=%d,%d,%d face=%d\n", hit.fields.b,
                hit.fields.c, hit.fields.d, hit.fields.e);
    CHECK(hit.fields.a == kinds.a && hit.fields.b == 10 && hit.fields.c == 64 &&
          hit.fields.d == 8 && hit.fields.e == 5 && pulse_time(f, &iron_pulse->before) == 0);
    const uint64_t clicks = f->state.gameplay_right_clicks, blocks = f->state.gameplay_block_uses,
                   air = f->state.gameplay_air_uses, used = f->state.gameplay_used_statistics,
                   counts = f->state.gameplay_stack_count_stores,
                   placed = f->state.gameplay_placed_blocks,
                   sounds = f->state.gameplay_placement_sounds,
                   clears = f->state.gameplay_selected_slot_clears;
    const uint64_t activations = f->state.gameplay_block_activations;
    const size_t events = f->state.mouse_events;
    const uint64_t first_frame = f->state.frames, first_tick = f->state.ticks;
    iron_pulse->active = f;
    CHECK(bed_button(f, true, true) == 0 && bed_button(f, true, false) == 0);
    bool drained = false, observed = false;
    int32_t click_frame_ticks = 0;
    const uint64_t limit = SDL_GetTicks() + 10000;
    do {
        CHECK(bed_frame(f) == 0 && repeat_focus_state(f, "press") == 0);
        if (click_frame_ticks == 0 && f->state.gameplay_block_uses > blocks)
            click_frame_ticks = f->state.clocks.tick_returns;
        const mc_client_gameplay_input *input = f->state.gameplay_input;
        if (input != NULL && input->block_uses != 0 && input->use_state.on_block) {
            const mc_singleplayer_use_state *use = &input->use_state;
            CHECK(input->returned && !input->failed && input->use_call == NULL && use->returned &&
                  use->activation_entered && use->activation_returned && use->activated &&
                  use->result && use->clicked_id == 77 && !use->item_entered &&
                  !use->count_stored && !use->statistic_returned);
            observed = true;
        }
        mc_client_sdk_input_state state;
        mc_client_sdk_bytes_state read, buttons, queue;
        CHECK(mc_client_sdk_input_inspect(mc_client_display_inputs(f->app->display), &state) &&
              mc_client_sdk_bytes_inspect(state.mouse_read, &read) &&
              mc_client_sdk_queue_inspect(state.mouse_events, &queue) &&
              mc_client_sdk_bytes_inspect(state.buttons, &buttons) && buttons.limit > 1 &&
              buttons.data[0] == 0 && buttons.data[1] == 0);
        drained = f->state.mouse_events >= events + 2 && read.position == read.limit &&
                  queue.position == 0 && state.pending_native_event == NULL;
        if (drained && f->state.gameplay_block_uses == blocks + 1)
            break;
    } while (SDL_GetTicks() < limit && SDL_GetTicks() < bed_scene->deadline);
    /* A later tick in the click frame may have replaced the borrowed input receipt. */
    const mc_client_gameplay_input *latest = f->state.gameplay_input;
    const bool completed_activation = f->state.gameplay_block_activations == activations + 1;
    const bool replaced = click_frame_ticks > 1 && latest != NULL && latest->returned &&
                          !latest->failed && latest->block_uses == 0 && latest->use_call == NULL;
    if (!drained || (!observed && !replaced) || !completed_activation ||
        f->state.gameplay_right_clicks != clicks + 1 ||
        f->state.gameplay_block_uses != blocks + 1) {
        fprintf(stderr,
                "IRON_PULSE_PRESS_FAILURE frames=%" PRIu64 " ticks=%" PRIu64
                " last-frame-ticks=%d mouse-events=%zu drained=%d last-use-observed=%d"
                " right-clicks=%" PRIu64 " block-uses=%" PRIu64 " air-uses=%" PRIu64
                " last-tick-mouse=%zu last-tick-stale=%zu last-tick-block=%zu\n",
                f->state.frames - first_frame, f->state.ticks - first_tick,
                f->state.clocks.tick_returns, f->state.mouse_events - events, drained, observed,
                f->state.gameplay_right_clicks - clicks, f->state.gameplay_block_uses - blocks,
                f->state.gameplay_air_uses - air, latest == NULL ? 0 : latest->mouse_events,
                latest == NULL ? 0 : latest->stale_mouse_events,
                latest == NULL ? 0 : latest->block_uses);
    }
    CHECK(drained && completed_activation && (observed || replaced) &&
          f->state.gameplay_right_clicks == clicks + 1 &&
          f->state.gameplay_block_uses == blocks + 1 && f->state.gameplay_air_uses == air &&
          f->state.gameplay_used_statistics == used &&
          f->state.gameplay_stack_count_stores == counts &&
          f->state.gameplay_placed_blocks == placed &&
          f->state.gameplay_placement_sounds == sounds &&
          f->state.gameplay_selected_slot_clears == clears && !iron_pulse->observer_failed &&
          pulse_cells(f, !iron_pulse->random_released) == 0 && pulse_inventory(f) == 0 &&
          pulse_time(f, &iron_pulse->pressed) == 0 &&
          pulse_schedule(f, true, iron_pulse->record == NULL) == 0 &&
          iron_pulse->due >= iron_pulse->before + 20 &&
          iron_pulse->due <= iron_pulse->pressed + 20 && iron_pulse->pressed < iron_pulse->due);
    printf("IRON_PULSE_ACTIVATION returned=1 direct-child=%d click-frame-ticks=%d\n", observed,
           click_frame_ticks);
    printf("IRON_PULSE_PRESS SDK-right-tap=1 picked=10,64,8:5 activated=77 empty-hand=1 "
           "drained=1 count-stores=0 used=0 before=%" PRId64 " pressed=%" PRId64 " due=%" PRId64
           "\n",
           iron_pulse->before, iron_pulse->pressed, iron_pulse->due);
    CHECK(pulse_draw(f, "after-press", true) == 0);
    return 0;
}

static int pulse_release(fixture *f) {
    bed_scene->phase = "scheduled-release";
    const uint64_t limit = SDL_GetTicks() + 10000;
    size_t pending_frames = 0;
    int64_t time = 0;
    CHECK(pulse_time(f, &time) == 0);
    while (time < iron_pulse->due && SDL_GetTicks() < limit &&
           SDL_GetTicks() < bed_scene->deadline) {
        CHECK(!iron_pulse->observer_failed && pulse_cells(f, !iron_pulse->random_released) == 0 &&
              pulse_schedule(f, true, false) == 0 && bed_frame(f) == 0 &&
              repeat_focus_state(f, "scheduled-release") == 0 && pulse_time(f, &time) == 0);
        ++pending_frames;
    }
    iron_pulse->active = NULL;
    CHECK(!iron_pulse->observer_failed && time >= iron_pulse->due && pending_frames > 0 &&
          pulse_cells(f, false) == 0 && pulse_schedule(f, false, false) == 0 &&
          pulse_inventory(f) == 0);
    iron_pulse->released = time;
    mc_scheduled_tick_release(iron_pulse->record);
    iron_pulse->record = NULL;
    printf("IRON_PULSE_RANDOM early=%d time=%" PRId64 " powered-frame=%d\n",
           iron_pulse->random_released, iron_pulse->random_released ? iron_pulse->random_time : -1,
           iron_pulse->powered_frame);
    printf("IRON_PULSE_RELEASE Timer=1 World-ticks=1 force=0 direct-release=0 due=%" PRId64
           " observed=%" PRId64 " waiting-frames=%zu button=1 lower=1 upper=9 E=0 F=0\n",
           iron_pulse->due, time, pending_frames);
    CHECK(pulse_draw(f, "released", false) == 0);
    return 0;
}

static int pulse_save(fixture *f, bool reloaded) {
    bed_scene->phase = "SDK-Escape";
    mc_client_screen_transition_state transitions;
    mc_client_world_load_state load;
    CHECK(repeat_focus_state(f, bed_scene->phase) == 0 &&
          mc_client_screen_transitions_inspect(f->app->screen_transitions, &transitions) &&
          transitions.world_load != NULL &&
          mc_client_world_load_inspect(transitions.world_load, &load) && load.source_returned &&
          load.world == iron_pulse->world && load.player == iron_pulse->player);
    const size_t screens = transitions.screens, keyboard = f->state.keyboard_events;
    CHECK(push_escape(f, true) == 0 && push_escape(f, false) == 0 && transfer(f) == 0);
    const uint64_t limit = SDL_GetTicks() + 10000;
    while (f->app->r == NULL && SDL_GetTicks() < limit)
        CHECK(bed_native_focus(f) == 0 && bed_frame(f) == 0);
    mc_client_source_da *pause = f->app->r;
    mc_client_pause_screen_state paused;
    mc_client_screen_error error;
    CHECK(pause != NULL && pause->kind == MC_CLIENT_SCREEN_PAUSE && !f->app->N &&
          atomic_load(&f->app->o) && f->state.keyboard_events == keyboard + 2 &&
          mc_client_screen_pause_inspect((mc_client_source_oz *)pause, &paused, &error) ==
              MC_CLIENT_SCREEN_OK &&
          paused.last_initialization_returned &&
          mc_client_screen_transitions_inspect(f->app->screen_transitions, &transitions) &&
          transitions.screens == screens + 1 && pulse_inventory(f) == 0 &&
          pulse_cells(f, false) == 0 && pulse_schedule(f, false, false) == 0 &&
          pulse_picture(f, reloaded ? "reload-paused" : "paused") == 0 &&
          bed_player_nbt(f, reloaded ? "iron-pulse-player-reload-paused.nbt"
                                     : "iron-pulse-player-paused.nbt") == 0);
    printf("IRON_PULSE_PAUSE phase=%s SDK-Escape=1 source-pause=1 keyboard-drained=1 paused=1 "
           "health=20 inventory=empty\n",
           reloaded ? "reload" : "first");
    bed_scene->phase = "SDK-Save-and-Quit";
    CHECK(push_button(f, pause, 1, true) == 0 && push_button(f, pause, 1, false) == 0 &&
          transfer(f) == 0);
    do {
        CHECK(bed_native_focus(f) == 0 && bed_frame(f) == 0 &&
              mc_client_screen_transitions_inspect(f->app->screen_transitions, &transitions) &&
              mc_client_world_load_inspect(transitions.world_load, &load));
        if (load.leave.started)
            break;
        CHECK(f->app->r == pause && !f->app->N && atomic_load(&f->app->o));
    } while (SDL_GetTicks() < limit && SDL_GetTicks() < bed_scene->deadline);
    CHECK(load.world == iron_pulse->world && load.player == iron_pulse->player &&
          load.leave.calls == 1 && load.leave.started && load.leave.source_returned &&
          !load.leave.failed && load.leave.pc == 366 && load.leave.i_cleared &&
          load.leave.f_cleared && load.leave.h_cleared && load.leave.failure != NULL &&
          load.leave.failure->status == MC_CLIENT_WORLD_LOAD_OK && load.leave.saving != NULL &&
          load.leave.saving->status == MC_CHUNK_LIFECYCLE_OK && f->app->i == NULL &&
          f->app->h == NULL && f->app->active_world == NULL && f->app->r != NULL &&
          f->app->r != pause && f->app->r->kind == MC_CLIENT_SCREEN_MAIN_MENU &&
          transitions.screens == screens + 2 && bed_native_focus(f) == 0 && bed_frame(f) == 0 &&
          f->app->active_world == NULL && f->app->r->kind == MC_CLIENT_SCREEN_MAIN_MENU &&
          pulse_picture(f, reloaded ? "reload-title" : "title") == 0);
    printf(
        "IRON_PULSE_SAVE phase=%s SDK-button=1 source-leave=366 Player=1 circuit=1 new-title=1\n",
        reloaded ? "reload" : "first");
    return 0;
}

/* Keep timing opt-in. The normal gameplay test still saves immediately.
 * No file writes, readbacks or diagnostic prints occur inside the sample. */
static int pulse_measure_frames(fixture *f) {
    enum { warmup = 120, samples = 180 };

    uint64_t starts[samples + 1];
    CHECK(bed_native_focus(f) == 0);
    for (int i = 0; i < warmup; ++i)
        CHECK(bed_frame(f) == 0 && f->app->r == NULL && !atomic_load(&f->app->o));
    const mc_client_menu_loop_state before = f->state;
    int64_t start_time, end_time;
    mc_chunk_provider_cache_observation first, last;
    CHECK(pulse_time(f, &start_time) == 0 &&
          mc_chunk_provider_cache_observe(f->app->active_world->fields.v, &first));
    for (int i = 0; i < samples; ++i) {
        starts[i] = SDL_GetTicksNS();
        CHECK(bed_frame(f) == 0 && f->app->r == NULL && !atomic_load(&f->app->o));
    }
    starts[samples] = SDL_GetTicksNS();
    CHECK(pulse_time(f, &end_time) == 0 &&
          mc_chunk_provider_cache_observe(f->app->active_world->fields.v, &last) &&
          bed_native_focus(f) == 0 && f->state.frames - before.frames == samples &&
          f->state.world_draws - before.world_draws == samples &&
          f->state.hud_draws - before.hud_draws == samples &&
          f->state.random_chunk_samples > before.random_chunk_samples &&
          f->state.random_display_samples > before.random_display_samples &&
          last.misses >= first.misses && first.owned && last.owned);
    printf("PULSE_SAMPLE ticks=%" PRIu64 " world=%" PRIu64 " time=%" PRId64 " misses=%" PRIu64
           " chunks=%zu,%zu intervals=",
           f->state.ticks - before.ticks, f->state.world_tick_returns - before.world_tick_returns,
           mc_java_i64_sub(end_time, start_time), last.misses - first.misses, first.map_count,
           last.map_count);
    for (int i = 0; i < samples; ++i) {
        CHECK(starts[i + 1] > starts[i]);
        printf("%s%" PRIu64, i == 0 ? "" : ",", starts[i + 1] - starts[i]);
    }
    putchar('\n');
    return 0;
}

static int pulse_choose(fixture *f, bool measure, const char *stage) {
    const uint64_t start = measure ? SDL_GetTicksNS() : 0;
    CHECK(bed_choose(f) == 0);
    if (measure)
        printf("PULSE_SELECT %s=%" PRIu64 "\n", stage, SDL_GetTicksNS() - start);
    return 0;
}

static int pulse_run(fixture *f) {
    const bool measure = SDL_getenv("MC_PULSE_MEASURE_FRAMES") != NULL;
    bed_scene->phase = "loading";
    CHECK(pulse_monitor(f) == 0 && repeat_statistics_controls(f, true) == 0 &&
          mc_client_menu_loop_create(f->bootstrap, &f->loop) &&
          mc_client_menu_loop_inspect(f->loop, &f->state) && ticks(f, 2) == 0 &&
          pulse_choose(f, measure, "first") == 0);
    iron_pulse->world = f->app->active_world;
    iron_pulse->player = f->app->h;
    mc_entity_snapshot pose;
    CHECK(pulse_inventory(f) == 0 && pulse_cells(f, false) == 0 &&
          pulse_schedule(f, false, false) == 0 &&
          mc_entity_get_snapshot(f->app->h, &pose) == MC_ENTITY_OK && pose.bounds != NULL &&
          pose.base.x == 12.5 && pose.base.z == 8.5 && pose.bounds->min_y == 64 &&
          pose.base.yaw == 90 && pose.base.aT == 26);
    puts("IRON_PULSE_LOAD pre-bootstrap-only=1 empty-hand=1 planks=5 Button=77:1 IronDoor=71:1,9 "
         "feet=64 yaw=90 pitch=26");
    CHECK(pulse_draw(f, "before", false) == 0 && pulse_press(f) == 0 && pulse_release(f) == 0);
    reload_epoch first, current;
    CHECK(reload_capture_epoch(f, &first) == 0 && pulse_save(f, false) == 0 &&
          reload_snapshot("iron-pulse-saved") == 0 && pulse_choose(f, measure, "reload") == 0 &&
          reload_capture_epoch(f, &current) == 0 && current.call != first.call &&
          current.world != first.world && current.player != first.player &&
          current.handler != first.handler && current.input != first.input &&
          current.controller != first.controller);
    mc_client_world_load_state old, loaded;
    CHECK(mc_client_world_load_inspect(first.call, &old) && old.superseded && old.source_returned &&
          old.leave.source_returned && old.leave.pc == 366 &&
          mc_client_world_load_inspect(current.call, &loaded) && loaded.source_returned &&
          loaded.player_load_returned && loaded.renderer != NULL &&
          loaded.renderer->source_returned && loaded.renderer->source_pc == 73 &&
          loaded.renderer->old_world == first.world && loaded.renderer->old_removed &&
          loaded.renderer->argument == current.world && loaded.renderer->registered &&
          loaded.renderer->rebuild_returned);
    iron_pulse->world = current.world;
    iron_pulse->player = current.player;
    CHECK(pulse_cells(f, false) == 0 && pulse_schedule(f, false, false) == 0 &&
          pulse_inventory(f) == 0 && pulse_draw(f, "reloaded", false) == 0 &&
          bed_player_nbt(f, "iron-pulse-player-reloaded.nbt") == 0);
    puts("IRON_PULSE_RELOAD SDK-reselect=1 distinct-load=1 distinct-world=1 distinct-player=1 "
         "distinct-handler=1 distinct-input=1 distinct-controller=1 Player-read=1 "
         "renderer-rebuilt=1 button=1 lower=1 upper=9 inventory=empty E=0 F=0");
    if (measure)
        CHECK(pulse_measure_frames(f) == 0);
    CHECK(pulse_save(f, true) == 0 && reload_snapshot("iron-pulse-resaved") == 0);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 3)
        return 2;
    (void)setvbuf(stdout, NULL, _IONBF, 0);
    fixture *f = calloc(1, sizeof(*f));
    if (f == NULL)
        return 2;
    bed_placement_work scene = {
        .directory = argv[2], .phase = "bootstrap", .deadline = SDL_GetTicks() + 210000};
    iron_pulse_work work = {0};
    bed_scene = &scene;
    iron_pulse = &work;
    const mc_client_application_options options = {.assets = argv[1],
                                                   .username = "Selection control",
                                                   .width = 854,
                                                   .height = 480,
                                                   .hidden = false};
    int result = 1;
    uint32_t frame_id = 0, canvas_id = 0;
    if (mc_client_bootstrap_open_standalone(&options, &f->bootstrap) == MC_CLIENT_BOOTSTRAP_OK) {
        f->app = mc_client_bootstrap_app(f->bootstrap);
        mc_client_frame_state host;
        if (f->app != NULL &&
            mc_client_source_frame_inspect(mc_client_bootstrap_frame(f->bootstrap), &host) &&
            host.frame_window != NULL && host.canvas_window != NULL) {
            frame_id = SDL_GetWindowID(host.frame_window);
            canvas_id = SDL_GetWindowID(host.canvas_window);
            result = pulse_run(f);
        }
    }
    if (result != 0 && f->app != NULL)
        native_focus_receipt(f, scene.phase);
    mc_scheduled_tick_release(work.record);
    work.record = NULL;
    if (f->app != NULL && scene.right_down)
        (void)bed_button(f, true, false);
    if (f->app != NULL && scene.left_down)
        (void)bed_button(f, false, false);
    work.active = NULL;
    const uint64_t cleanup = SDL_GetTicks() + 20000;
    while (f->loop != NULL && !mc_client_menu_loop_terminal_retire(&f->loop) &&
           SDL_GetTicks() < cleanup)
        SDL_Delay(1);
    mc_client_bootstrap_status closed;
    do {
        closed = mc_client_bootstrap_close(&f->bootstrap);
        if (closed == MC_CLIENT_BOOTSTRAP_BUSY)
            SDL_Delay(1);
    } while (closed == MC_CLIENT_BOOTSTRAP_BUSY && SDL_GetTicks() < cleanup);
    if (closed != MC_CLIENT_BOOTSTRAP_OK || f->bootstrap != NULL || f->loop != NULL ||
        frame_id == 0 || canvas_id == 0 || SDL_GetWindowFromID(frame_id) != NULL ||
        SDL_GetWindowFromID(canvas_id) != NULL)
        result = 1;
    if (result == 0)
        printf("IRON_PULSE_FINISH cleanup=1 windows-absent=1 checks=%u\n", checks);
    bed_scene = NULL;
    iron_pulse = NULL;
    free(f);
    return result;
}
