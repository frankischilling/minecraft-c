/* Actual SDK held-Door placement, wooden open/close and source Save and Quit.
 * Authored inputs exist only in saved files before bootstrap. */
#define MC_BED_PLACEMENT_ENTRY mc_door_placement_included_bed_main
#include "test_bed_placement.c"
#undef MC_BED_PLACEMENT_ENTRY

typedef struct door_work {
    const char *profile;
    int32_t item, block;
    bool refused, wood;
    mc_world_runtime *world;
    mc_entity *player;
} door_work;

static door_work *door_scene;

static int door_monitor(fixture *f) {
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
        printf("DOOR_PLACEMENT_MONITOR window=%s x=%d y=%d width=%d height=%d target=%s\n",
               i == 0 ? "frame" : "canvas", wx, wy, ww, wh, bounds);
    }
    return 0;
}

static int door_inventory(fixture *f, bool placed) {
    mc_local_player_snapshot player;
    mc_inventory_player_state inventory;
    mc_registry_statistic_view statistics;
    int32_t used = -1;
    CHECK(mc_local_player_get_snapshot(f->app->h, &player) == MC_ENTITY_OK &&
          player.living.Y == 20 && !player.player.u && player.player.private_a == 0 &&
          player.player.private_b == NULL && player.player.v == NULL &&
          mc_inventory_player_read_state(player.player.c, &inventory) && inventory.selected == 0 &&
          mc_registry_classes_inspect_statistics(f->app->registry, &statistics, NULL) ==
              MC_REGISTRY_OK &&
          statistics.E != NULL && statistics.E[door_scene->item] != NULL &&
          mc_client_stats_writer_value(f->app->stats_writer, statistics.E[door_scene->item], &used,
                                       NULL) == MC_CLIENT_STATS_OK &&
          used == (placed ? 1 : 0));
    for (int32_t i = 0; i < 36; ++i) {
        const mc_item_stack *stack = NULL;
        CHECK(mc_inventory_player_borrow(player.player.c, i, &stack, NULL) == MC_INVENTORY_OK);
        if (i == 0 && !placed) {
            mc_item_stack_fields fields;
            CHECK(stack != NULL && mc_item_stack_fields_get(stack, &fields) == MC_ITEM_STACK_OK &&
                  fields.id == door_scene->item && fields.count == 1 && fields.damage == 0);
        } else
            CHECK(stack == NULL);
    }
    return 0;
}

static int door_cell(fixture *f, int32_t y, int32_t id, int32_t metadata) {
    mc_chunk_state *chunk = bed_chunk(f);
    CHECK(chunk != NULL);
    const size_t index = (2u << 7u) | (size_t)y;
    CHECK(chunk->data->blocks[index] == id &&
          ((chunk->data->metadata[index >> 1u] >> ((index & 1u) * 4u)) & 15) == metadata);
    return 0;
}

static int door_cells(fixture *f, bool placed, bool open) {
    CHECK(door_cell(f, 63, 2, 0) == 0 &&
          door_cell(f, 64, placed ? door_scene->block : 0, placed ? (open ? 5 : 1) : 0) == 0 &&
          door_cell(f, 65,
                    placed                ? door_scene->block
                    : door_scene->refused ? 1
                                          : 0,
                    placed ? (open ? 13 : 9) : 0) == 0);
    return 0;
}

static int door_hit(fixture *f, bool placed, bool open) {
    mc_entity_hit_result_view hit;
    mc_entity_hit_kind_class_view kinds;
    CHECK(f->app->y != NULL && mc_entity_hit_result_inspect(f->app->y, &hit) == MC_ENTITY_HIT_OK &&
          mc_entity_hit_kind_class_inspect(f->app->entities, &kinds) == MC_ENTITY_HIT_OK);
    if (!(hit.fields.a == kinds.a && hit.fields.b == 0 && hit.fields.c == (placed ? 64 : 63) &&
          hit.fields.d == 2 && hit.fields.e == (placed ? (open ? 4 : 2) : 1)))
        fprintf(
            stderr,
            "DOOR_PLACEMENT_HIT_FAILURE phase=%s actual=%d,%d,%d face=%d expected-y=%d open=%d\n",
            bed_scene->phase, hit.fields.b, hit.fields.c, hit.fields.d, hit.fields.e,
            placed ? 64 : 63, (int)open);
    CHECK(hit.fields.a == kinds.a && hit.fields.b == 0 && hit.fields.c == (placed ? 64 : 63) &&
          hit.fields.d == 2 && hit.fields.e == (placed ? (open ? 4 : 2) : 1));
    return 0;
}

static int door_picture(fixture *f, const char *name) {
    char path[8192];
    CHECK(bed_path(name, path) == 0 && capture(f, path) == 0);
    return 0;
}

static int door_draw(fixture *f, const char *phase, bool placed, bool open) {
    bed_scene->phase = phase;
    for (size_t i = 0; i < 96 && SDL_GetTicks() < bed_scene->deadline; ++i) {
        CHECK(bed_frame(f) == 0 && repeat_focus_state(f, phase) == 0);
        const mc_client_world_frame_state *draw = f->state.world_frame;
        const mc_client_gui_ingame_draw_state *hud = f->state.hud;
        if (draw != NULL && draw->returned && draw->terrain_returned && draw->updates_returned &&
            draw->source_pc == 1013 && draw->terrain_count > 0 && hud != NULL && hud->returned &&
            hud->hotbar_returned && hud->slots_returned && hud->health == 20 &&
            hud->selected == 0 && hud->item_slots == (placed ? 0u : 1u) &&
            hud->empty_slots == (placed ? 9u : 8u)) {
            char name[96];
            snprintf(name, sizeof(name), "door-%s.png", phase);
            CHECK(door_cells(f, placed, open) == 0 && door_inventory(f, placed) == 0 &&
                  door_picture(f, name) == 0);
            printf("DOOR_PLACEMENT_FRAME phase=%s source-px=1013 terrain=1 HUD=1 health=20 "
                   "selected=0 item-slots=%d lower=%d upper=%d\n",
                   phase, placed ? 0 : 1, placed ? (open ? 5 : 1) : 0,
                   placed ? (open ? 13 : 9) : 0);
            return 0;
        }
    }
    return 1;
}

/* Every opportunity uses actual picked geometry and one queued SDK tap. */
static int door_tap(fixture *f, const char *phase, bool placement, bool open) {
    bed_scene->phase = phase;
    const bool accepted = !door_scene->refused;
    CHECK(bed_recent(f, f->state.ticks, 5) == 0 && repeat_focus_state(f, phase) == 0 &&
          door_hit(f, !placement, open) == 0 && door_cells(f, !placement, open) == 0);
    const uint64_t clicks = f->state.gameplay_right_clicks, blocks = f->state.gameplay_block_uses,
                   air = f->state.gameplay_air_uses, used = f->state.gameplay_used_statistics,
                   counts = f->state.gameplay_stack_count_stores,
                   placed = f->state.gameplay_placed_blocks,
                   sounds = f->state.gameplay_placement_sounds,
                   clears = f->state.gameplay_selected_slot_clears;
    const size_t events = f->state.mouse_events;
    CHECK(bed_button(f, true, true) == 0 && bed_button(f, true, false) == 0);
    bool drained = false, observed = false;
    for (size_t i = 0; i < 64 && SDL_GetTicks() < bed_scene->deadline; ++i) {
        CHECK(bed_frame(f) == 0 && repeat_focus_state(f, phase) == 0);
        const mc_client_gameplay_input *input = f->state.gameplay_input;
        if (input != NULL && input->block_uses != 0 && input->use_state.on_block) {
            const mc_singleplayer_use_state *use = &input->use_state;
            CHECK(input->returned && !input->failed && input->use_call == NULL && use->returned &&
                  use->activation_entered && use->activation_returned);
            if (placement) {
                CHECK(!use->activated && use->item_entered && use->item_returned &&
                      use->result == accepted && use->count_stored == accepted &&
                      use->statistic_returned == accepted && use->count_read == accepted &&
                      (!accepted || (use->count_before == 1 && use->count_after == 0)));
            } else
                CHECK(use->activated && use->result && !use->item_entered && !use->count_stored &&
                      !use->statistic_returned && use->clicked_id == door_scene->block);
            observed = true;
        }
        if (f->state.gameplay_block_uses == blocks + 1)
            observed = true;
        mc_client_sdk_input_state state;
        mc_client_sdk_bytes_state read, queue, buttons;
        CHECK(mc_client_sdk_input_inspect(mc_client_display_inputs(f->app->display), &state) &&
              mc_client_sdk_bytes_inspect(state.mouse_read, &read) &&
              mc_client_sdk_queue_inspect(state.mouse_events, &queue) &&
              mc_client_sdk_bytes_inspect(state.buttons, &buttons) && buttons.limit > 1 &&
              buttons.data[0] == 0 && buttons.data[1] == 0);
        drained = f->state.mouse_events >= events + 2 && read.position == read.limit &&
                  queue.position == 0 && state.pending_native_event == NULL;
        if (drained && f->state.gameplay_block_uses > blocks)
            break;
    }
    const uint64_t consumed = placement && accepted ? 1u : 0u;
    CHECK(drained && observed && door_cells(f, accepted, placement ? false : !open) == 0 &&
          door_inventory(f, accepted) == 0 && f->state.gameplay_right_clicks == clicks + 1 &&
          f->state.gameplay_block_uses == blocks + 1 &&
          f->state.gameplay_air_uses == air + (placement && !accepted ? 1u : 0u) &&
          f->state.gameplay_used_statistics == used + consumed &&
          f->state.gameplay_stack_count_stores == counts + consumed &&
          f->state.gameplay_placed_blocks == placed + consumed &&
          f->state.gameplay_placement_sounds == sounds &&
          f->state.gameplay_selected_slot_clears == clears + consumed);
    printf("DOOR_PLACEMENT_INPUT phase=%s SDK-right-tap=1 returned=1 block-uses=1 air-uses=%d "
           "consumed=%d used=%d placed=%d cleared=%d HU-sounds=0 drained=1\n",
           phase, placement && !accepted ? 1 : 0, (int)consumed, (int)consumed, (int)consumed,
           (int)consumed);
    return 0;
}

static int door_pause_save(fixture *f, bool reloaded) {
    bed_scene->phase = "SDK-Escape";
    mc_client_screen_transition_state transitions;
    mc_client_world_load_state load;
    CHECK(repeat_focus_state(f, bed_scene->phase) == 0 &&
          mc_client_screen_transitions_inspect(f->app->screen_transitions, &transitions) &&
          transitions.world_load != NULL &&
          mc_client_world_load_inspect(transitions.world_load, &load) && load.source_returned &&
          load.world == door_scene->world && load.player == door_scene->player);
    const size_t screens_before = transitions.screens, keyboard_before = f->state.keyboard_events;
    CHECK(push_escape(f, true) == 0 && push_escape(f, false) == 0 && transfer(f) == 0);
    for (size_t i = 0; i < 64 && SDL_GetTicks() < bed_scene->deadline; ++i) {
        CHECK(bed_native_focus(f) == 0 && bed_frame(f) == 0);
        if (f->app->r != NULL)
            break;
    }
    mc_client_source_da *pause = f->app->r;
    mc_client_pause_screen_state paused;
    mc_client_screen_error screen_error;
    CHECK(pause != NULL && pause->kind == MC_CLIENT_SCREEN_PAUSE && !f->app->N &&
          atomic_load(&f->app->o) && f->state.keyboard_events == keyboard_before + 2 &&
          mc_client_screen_pause_inspect((mc_client_source_oz *)pause, &paused, &screen_error) ==
              MC_CLIENT_SCREEN_OK &&
          paused.last_initialization_returned &&
          mc_client_screen_transitions_inspect(f->app->screen_transitions, &transitions) &&
          transitions.screens == screens_before + 1 &&
          door_inventory(f, !door_scene->refused) == 0 &&
          door_picture(f, reloaded ? "door-reload-paused.png" : "door-paused.png") == 0 &&
          bed_player_nbt(f, reloaded ? "door-player-reload-paused.nbt"
                                     : "door-player-paused.nbt") == 0);
    printf("%s profile=%s escape-sdk=1 source-pause=1 keyboard-drained=1 "
           "simulation-paused=1 health=20 count=%d\n",
           reloaded ? "DOOR_PLACEMENT_RELOAD_PAUSE" : "DOOR_PLACEMENT_PAUSE", door_scene->profile,
           door_scene->refused ? 1 : 0);
    bed_scene->phase = "SDK-Save-and-Quit";
    CHECK(push_button(f, pause, 1, true) == 0 && push_button(f, pause, 1, false) == 0 &&
          transfer(f) == 0);
    for (size_t i = 0; i < 64 && SDL_GetTicks() < bed_scene->deadline; ++i) {
        CHECK(bed_native_focus(f) == 0 && bed_frame(f) == 0 &&
              mc_client_screen_transitions_inspect(f->app->screen_transitions, &transitions) &&
              mc_client_world_load_inspect(transitions.world_load, &load));
        if (load.leave.started)
            break;
        CHECK(f->app->r == pause && !f->app->N && atomic_load(&f->app->o));
    }
    CHECK(load.world == door_scene->world && load.player == door_scene->player &&
          load.leave.calls == 1 && load.leave.started && load.leave.source_returned &&
          !load.leave.failed && load.leave.pc == 366 && load.leave.i_cleared &&
          load.leave.f_cleared && load.leave.h_cleared && load.leave.failure != NULL &&
          load.leave.failure->status == MC_CLIENT_WORLD_LOAD_OK && load.leave.saving != NULL &&
          load.leave.saving->status == MC_CHUNK_LIFECYCLE_OK && f->app->i == NULL &&
          f->app->h == NULL && f->app->active_world == NULL && f->app->r != NULL &&
          f->app->r != pause && f->app->r->kind == MC_CLIENT_SCREEN_MAIN_MENU &&
          transitions.screens == screens_before + 2 && bed_native_focus(f) == 0 &&
          bed_frame(f) == 0 && f->app->active_world == NULL &&
          f->app->r->kind == MC_CLIENT_SCREEN_MAIN_MENU &&
          door_picture(f, reloaded ? "door-reload-title.png" : "door-title.png") == 0);
    printf("%s profile=%s button-id=1 source-leave=366 saved-Player=1 "
           "saved-two-halves=%d "
           "new-title=1\n",
           reloaded ? "DOOR_PLACEMENT_RELOAD_SAVE" : "DOOR_PLACEMENT_SAVE", door_scene->profile,
           !door_scene->refused);
    return 0;
}

static int door_reload(fixture *f, const reload_epoch *previous) {
    bed_scene->phase = "SDK-reselect";
    reload_epoch current;
    /* The existing menu helper selects the real alpha row and Play button.
     * Unlike the broad reload fixture, this authored scene has no marker block. */
    CHECK(reload_snapshot("door-saved") == 0 && bed_choose(f) == 0 &&
          reload_capture_epoch(f, &current) == 0 && current.call != previous->call &&
          current.world != previous->world && current.player != previous->player &&
          current.handler != previous->handler && current.input != previous->input &&
          current.controller != previous->controller);
    mc_client_world_load_state old, loaded;
    CHECK(mc_client_world_load_inspect(previous->call, &old) && old.superseded &&
          old.source_returned && old.leave.source_returned && old.leave.pc == 366 &&
          mc_client_world_load_inspect(current.call, &loaded) && loaded.source_returned &&
          loaded.player_load_returned && loaded.renderer != NULL &&
          loaded.renderer->source_returned && loaded.renderer->source_pc == 73 &&
          loaded.renderer->old_world == previous->world && loaded.renderer->old_removed &&
          loaded.renderer->argument == current.world && loaded.renderer->registered &&
          loaded.renderer->rebuild_returned);
    door_scene->world = current.world;
    door_scene->player = current.player;
    CHECK(door_cells(f, true, false) == 0 && door_inventory(f, true) == 0 &&
          door_draw(f, "reloaded", true, false) == 0 && door_hit(f, true, false) == 0 &&
          bed_player_nbt(f, "door-player-reloaded.nbt") == 0);
    puts("DOOR_PLACEMENT_RELOAD folder=alpha SDK-reselect=1 distinct-load=1 distinct-world=1 "
         "distinct-player=1 distinct-handler=1 distinct-input=1 distinct-controller=1 "
         "saved-player-read=1 renderer-rebuilt=1 lower=64:1 upper=64:9 count=0 used=1");
    CHECK(door_tap(f, "reload-open", false, false) == 0 &&
          door_draw(f, "reload-opened", true, true) == 0 && door_pause_save(f, true) == 0 &&
          reload_snapshot("door-resaved") == 0);
    return 0;
}

static int door_run(fixture *f) {
    bed_scene->phase = "loading";
    CHECK(door_monitor(f) == 0 && repeat_statistics_controls(f, true) == 0 &&
          mc_client_menu_loop_create(f->bootstrap, &f->loop) &&
          mc_client_menu_loop_inspect(f->loop, &f->state) && ticks(f, 2) == 0 &&
          bed_choose(f) == 0);
    door_scene->world = f->app->active_world;
    door_scene->player = f->app->h;
    mc_entity_snapshot pose;
    CHECK(door_inventory(f, false) == 0 && door_cells(f, false, false) == 0 &&
          mc_entity_get_snapshot(f->app->h, &pose) == MC_ENTITY_OK && pose.bounds != NULL &&
          pose.base.x == .5 && pose.base.z == .5 && pose.bounds->min_y == 64 &&
          pose.base.yaw == (door_scene->wood ? -10.0f : 0.0f) && pose.base.aT == 41 &&
          f->app->active_world->fields.f < 4);
    printf("DOOR_PLACEMENT_LOAD profile=%s item=%d count=1 block=%d lower-air=1 upper=%d "
           "selected=0 feet=64 yaw=%d pitch=41 pre-bootstrap-only=1\n",
           door_scene->profile, door_scene->item, door_scene->block, door_scene->refused ? 1 : 0,
           door_scene->wood ? -10 : 0);
    CHECK(door_draw(f, "before", false, false) == 0 && door_tap(f, "place", true, false) == 0 &&
          door_draw(f, door_scene->refused ? "refused" : "placed", !door_scene->refused, false) ==
              0);
    if (door_scene->wood)
        CHECK(door_tap(f, "open", false, false) == 0 && door_draw(f, "opened", true, true) == 0 &&
              door_tap(f, "close", false, true) == 0 && door_draw(f, "closed", true, false) == 0);
    reload_epoch first;
    if (door_scene->wood)
        CHECK(reload_capture_epoch(f, &first) == 0);
    CHECK(door_pause_save(f, false) == 0);
    if (door_scene->wood)
        CHECK(door_reload(f, &first) == 0);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 4 || (strcmp(argv[2], "wood") != 0 && strcmp(argv[2], "iron") != 0 &&
                      strcmp(argv[2], "refused") != 0))
        return 2;
    (void)setvbuf(stdout, NULL, _IONBF, 0);
    fixture *f = calloc(1, sizeof(*f));
    if (f == NULL)
        return 2;
    bed_placement_work scene = {
        .directory = argv[3], .phase = "bootstrap", .deadline = SDL_GetTicks() + 210000};
    door_work work = {.profile = argv[2],
                      .item = strcmp(argv[2], "iron") == 0 ? 330 : 324,
                      .block = strcmp(argv[2], "iron") == 0 ? 71 : 64,
                      .refused = strcmp(argv[2], "refused") == 0,
                      .wood = strcmp(argv[2], "wood") == 0};
    bed_scene = &scene;
    door_scene = &work;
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
            result = door_run(f);
        }
    }
    if (result != 0 && f->app != NULL)
        native_focus_receipt(f, scene.phase);
    if (f->app != NULL && scene.right_down)
        (void)bed_button(f, true, false);
    if (f->app != NULL && scene.left_down)
        (void)bed_button(f, false, false);
    const uint64_t cleanup_deadline = SDL_GetTicks() + 20000;
    while (f->loop != NULL && !mc_client_menu_loop_terminal_retire(&f->loop) &&
           SDL_GetTicks() < cleanup_deadline)
        SDL_Delay(1);
    mc_client_bootstrap_status closed = MC_CLIENT_BOOTSTRAP_BUSY;
    do {
        closed = mc_client_bootstrap_close(&f->bootstrap);
        if (closed == MC_CLIENT_BOOTSTRAP_BUSY)
            SDL_Delay(1);
    } while (closed == MC_CLIENT_BOOTSTRAP_BUSY && SDL_GetTicks() < cleanup_deadline);
    if (closed != MC_CLIENT_BOOTSTRAP_OK || f->bootstrap != NULL || f->loop != NULL ||
        frame_id == 0 || canvas_id == 0 || SDL_GetWindowFromID(frame_id) != NULL ||
        SDL_GetWindowFromID(canvas_id) != NULL)
        result = 1;
    if (result == 0)
        printf("DOOR_PLACEMENT_FINISH cleanup=1 windows-absent=1 checks=%u\n", checks);
    door_scene = NULL;
    bed_scene = NULL;
    free(f);
    return result;
}
