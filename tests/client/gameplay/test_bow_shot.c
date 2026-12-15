/* Saved Bow/ammo, one genuine SDK right tap toward the actual sky, real
 * Player Arrow publication/flight and ordinary SDK save. No direct use/tick. */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include "client/runtime/menu_loop.h"
static bool bow_observed_frame(mc_client_menu_loop *);
#define mc_client_menu_loop_frame bow_observed_frame
#define MC_BED_PLACEMENT_ENTRY mc_bow_shot_included_bed_main
#include "test_bed_placement.c"
#undef MC_BED_PLACEMENT_ENTRY
#undef mc_client_menu_loop_frame
#include "mc/entity/arrow/construction.h"
#include "mc/entity/nbt/factory.h"
#include "mc/inventory/player_current.h"

typedef struct bow_work {
    fixture *fixture;
    const char *profile;
    mc_world_runtime *world;
    mc_entity *player, *arrow; /* Borrow current World membership only. */
    const mc_item_stack *bow, *ammo;
    int32_t initial_ammo, remaining_ammo;
    bool valid, arrow_seen;
    uintptr_t arrow_identity;
} bow_work;

static bow_work *bow_scene;

/* Passive test-only observations after the unchanged ordinary frame. The
 * live World owns the inspected Arrow; no callback, constructor or publication
 * is replaced, and no pointer is followed after its World leaves. */
static bool bow_observed_frame(mc_client_menu_loop *loop) {
    const bool returned = mc_client_menu_loop_frame(loop);
    bow_work *work = bow_scene;
    if (work != NULL && work->fixture != NULL && work->fixture->loop == loop) {
        fixture *f = work->fixture;
        mc_world_runtime *world = f->app->active_world;
        if (world != NULL && world->fields.b != NULL) {
            size_t arrows = 0;
            for (size_t i = 0; i < world->fields.b->count; ++i) {
                mc_entity *entity = (mc_entity *)world->fields.b->items[i];
                if (entity == NULL || !mc_entity_is_kind(entity, MC_ENTITY_CLASS_KIND_ARROW))
                    continue;
                ++arrows;
                mc_arrow_state arrow;
                work->valid &= mc_arrow_inspect(entity, &arrow) && arrow.phase == MC_ENTITY_READY &&
                               arrow.constructor_pc == 289 && !arrow.constructor_active &&
                               !arrow.heading_active && arrow.fields.a &&
                               arrow.fields.c == f->app->h && entity->storage_source == NULL &&
                               entity->base.world == world && entity->classes == f->app->entities &&
                               entity->base.bF && !entity->base.be;
                if (work->arrow_seen && work->arrow_identity != (uintptr_t)entity)
                    work->valid = false;
                work->arrow_seen = true;
                work->arrow_identity = (uintptr_t)entity;
                work->arrow = entity;
            }
            work->valid &= arrows <= 1 && (work->initial_ammo != 0 || arrows == 0);
        }
        if (!returned || !work->valid) {
            mc_client_menu_loop_inspect(loop, &f->state);
            creature_tick_diagnostics(f);
            fprintf(stderr,
                    "BOW_SHOT_FAILURE phase=%s source=%s.%s:%" PRId64
                    " operation=%s observer-valid=%d\n",
                    bed_scene->phase,
                    f->state.source_class == NULL ? "none" : f->state.source_class,
                    f->state.source_method == NULL ? "none" : f->state.source_method,
                    f->state.source_pc, f->state.operation == NULL ? "none" : f->state.operation,
                    (int)work->valid);
        }
    }
    return returned && (work == NULL || work->valid);
}

static int bow_monitor(fixture *f) {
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
        printf("BOW_SHOT_MONITOR window=%s x=%d y=%d width=%d height=%d target=%s\n",
               i == 0 ? "frame" : "canvas", wx, wy, ww, wh, bounds);
    }
    return 0;
}

static int bow_inventory(fixture *f, int32_t count, bool initial) {
    mc_local_player_snapshot player;
    mc_inventory_player_state inventory;
    CHECK(mc_local_player_get_snapshot(f->app->h, &player) == MC_ENTITY_OK &&
          player.living.Y == 20 && !player.player.u &&
          mc_inventory_player_read_state(player.player.c, &inventory) && inventory.selected == 0 &&
          inventory.cursor == NULL && inventory.main_slots != NULL &&
          inventory.armor_slots != NULL);
    for (int32_t i = 0; i < 36; ++i) {
        const mc_item_stack *stack = NULL;
        CHECK(mc_inventory_player_borrow(player.player.c, i, &stack, NULL) == MC_INVENTORY_OK);
        if (i == 0 || (i == 1 && count > 0)) {
            mc_item_stack_fields fields;
            CHECK(stack != NULL && mc_item_stack_fields_get(stack, &fields) == MC_ITEM_STACK_OK &&
                  fields.id == (i == 0 ? 261 : 262) && fields.count == (i == 0 ? 1 : count) &&
                  fields.damage == 0);
            if (initial) {
                if (i == 0)
                    bow_scene->bow = stack;
                else
                    bow_scene->ammo = stack;
            } else
                CHECK(stack == (i == 0 ? bow_scene->bow : bow_scene->ammo));
        } else
            CHECK(stack == NULL);
    }
    for (size_t i = 0; i < 4; ++i)
        CHECK(inventory.armor_slots[i] == NULL);
    mc_registry_statistic_view statistics;
    int32_t used = -1;
    CHECK(mc_registry_classes_inspect_statistics(f->app->registry, &statistics, NULL) ==
              MC_REGISTRY_OK &&
          statistics.E != NULL && statistics.E[261] != NULL &&
          mc_client_stats_writer_value(f->app->stats_writer, statistics.E[261], &used, NULL) ==
              MC_CLIENT_STATS_OK &&
          used == 0);
    return 0;
}

static int bow_loaded(fixture *f) {
    mc_world_runtime *world = f->app->active_world;
    CHECK(world != NULL && world->fields.b != NULL && world->fields.b->count == 1 &&
          world->fields.b->items[0] == f->app->h && f->app->i == f->app->h && !world->fields.B &&
          bow_inventory(f, bow_scene->initial_ammo, true) == 0 && !bow_scene->arrow_seen);
    bow_scene->world = world;
    bow_scene->player = f->app->h;
    mc_entity_vector *look = NULL;
    mc_entity_view_error *view = calloc(1, sizeof(*view));
    CHECK(view != NULL &&
          mc_entity_living_look_current(f->app->h, mc_client_bootstrap_math(f->bootstrap), &look,
                                        view) == MC_ENTITY_VIEW_OK &&
          look != NULL && look->y > .2 && look->z > .7);
    printf("BOW_SHOT_LOAD profile=%s saved-Player=1 bow=261 selected=0 ammo=%d "
           "saved-Arrows=0 sky-look=%a,%a,%a same-world-and-classes=1\n",
           bow_scene->profile, bow_scene->initial_ammo, look->x, look->y, look->z);
    CHECK(mc_entity_vector_release(f->app->entities, look) == MC_ENTITY_OK);
    free(view);
    return 0;
}

static int bow_picture(fixture *f, const char *name) {
    char path[8192];
    CHECK(bed_path(name, path) == 0 && capture(f, path) == 0);
    return 0;
}

static int bow_tap(fixture *f) {
    /* Wait for an ordinary short source frame before offering the sole tap.
     * Observe its existing P; never rewrite clocks or filter queued input. */
    const uint64_t tick_before = f->state.ticks, deadline = SDL_GetTicks() + 60000;
    int64_t age = INT64_MAX;
    for (size_t i = 0; i < 64 && SDL_GetTicks() < deadline; ++i) {
        int64_t now;
        CHECK(bed_frame(f) == 0 && mc_platform_current_time_millis(&now) == MC_PLATFORM_MILLIS_OK);
        age = mc_java_i64_sub(now, f->app->P);
        if (f->state.ticks > tick_before && age <= 100)
            break;
    }
    CHECK(f->state.ticks > tick_before && age <= 100 && f->app->r == NULL && f->app->N);
    const uint64_t clicks = f->state.gameplay_right_clicks, air = f->state.gameplay_air_uses,
                   used = f->state.gameplay_used_statistics,
                   counts = f->state.gameplay_stack_count_stores,
                   placed = f->state.gameplay_placed_blocks,
                   sounds = f->state.gameplay_placement_sounds,
                   clears = f->state.gameplay_selected_slot_clears,
                   equip = f->state.gameplay_equip_resets;
    const size_t events = f->state.mouse_events;
    CHECK(bed_button(f, true, true) == 0 && bed_button(f, true, false) == 0);
    bool drained = false, observed = false;
    for (size_t frames = 0; frames < 64 && SDL_GetTicks() < deadline; ++frames) {
        CHECK(bed_frame(f) == 0);
        if (!observed && f->state.gameplay_air_uses > air) {
            /* Later ticks in this frame may replace the last-input record.
             * Compare persistent source totals below; inspect only completed
             * native child retirement in this borrowed final-tick view. */
            const mc_client_gameplay_input *input = f->state.gameplay_input;
            CHECK(input != NULL && input->returned && !input->failed && input->use_call == NULL &&
                  input->click_air_stack == NULL && input->click_block_stack == NULL &&
                  input->use_state.item == NULL);
            observed = true;
        }
        mc_client_sdk_input_state input;
        mc_client_sdk_bytes_state read, queue, buttons;
        CHECK(mc_client_sdk_input_inspect(mc_client_display_inputs(f->app->display), &input) &&
              mc_client_sdk_bytes_inspect(input.mouse_read, &read) &&
              mc_client_sdk_queue_inspect(input.mouse_events, &queue) &&
              mc_client_sdk_bytes_inspect(input.buttons, &buttons) && buttons.limit > 1 &&
              buttons.data[1] == 0);
        drained = f->state.mouse_events >= events + 2 && read.position == read.limit &&
                  queue.position == 0 && input.pending_native_event == NULL;
        if (drained && observed)
            break;
    }
    const uint64_t sound_returns = bow_scene->initial_ammo > 0 ? 1u : 0u;
    const bool matched =
        drained && observed && f->state.gameplay_right_clicks == clicks + 1 &&
        f->state.gameplay_air_uses == air + 1 && f->state.gameplay_used_statistics == used &&
        f->state.gameplay_stack_count_stores == counts &&
        f->state.gameplay_placed_blocks == placed &&
        f->state.gameplay_placement_sounds == sounds + sound_returns &&
        f->state.gameplay_selected_slot_clears == clears && f->state.gameplay_equip_resets == equip;
    if (!matched)
        fprintf(
            stderr,
            "[bow-input-diagnostic] profile=%s drained=%d observed=%d "
            "right=%" PRIu64 " air=%" PRIu64 " used=%" PRIu64 " count-stores=%" PRIu64
            " placed=%" PRIu64 " sound-returns=%" PRIu64 " clears=%" PRIu64 " equip=%" PRIu64 "\n",
            bow_scene->profile, (int)drained, (int)observed,
            f->state.gameplay_right_clicks - clicks, f->state.gameplay_air_uses - air,
            f->state.gameplay_used_statistics - used, f->state.gameplay_stack_count_stores - counts,
            f->state.gameplay_placed_blocks - placed, f->state.gameplay_placement_sounds - sounds,
            f->state.gameplay_selected_slot_clears - clears,
            f->state.gameplay_equip_resets - equip);
    CHECK(matched);
    printf("BOW_SHOT_INPUT profile=%s taps=1 right-clicks=1 air-uses=1 "
           "bow-count-stores=0 used=0 cleared=0 equip-reset=0 sound-returns=%" PRIu64
           " child-retired=1 drained=1\n",
           bow_scene->profile, sound_returns);
    return 0;
}

static int bow_returned(fixture *f) {
    bool drawn = false;
    CHECK(bow_inventory(f, bow_scene->remaining_ammo, false) == 0 &&
          f->app->active_world == bow_scene->world && f->app->h == bow_scene->player);
    for (size_t i = 0; i < 64 && SDL_GetTicks() < bed_scene->deadline; ++i) {
        const mc_client_world_frame_state *draw = f->state.world_frame;
        const mc_client_gui_ingame_draw_state *hud = f->state.hud;
        const mc_client_held_item_draw_state *held =
            draw == NULL || draw->hand == NULL ? NULL : draw->hand->held_item;
        mc_client_entity_renderer_state renderer;
        mc_client_held_item_state live;
        const bool selected =
            mc_client_entity_renderer_inspect(f->app->t, &renderer) &&
            renderer.ra_occurrence != NULL &&
            mc_client_held_item_identity(renderer.ra_occurrence) == renderer.fields.c &&
            mc_client_held_item_inspect(renderer.ra_occurrence, &live) && live.ra_app == f->app &&
            live.ra_b == (const void *)bow_scene->bow && live.ra_g == 0 && live.ra_c == 1.0f;
        if (draw != NULL && draw->returned && draw->source_pc == 1013 &&
            draw->camera == bow_scene->player && draw->world == bow_scene->world &&
            draw->terrain_returned && draw->terrain_count > 0 && draw->hand_returned &&
            draw->hand != NULL && draw->hand->returned && draw->hand->held_returned &&
            held != NULL && held->returned && !held->empty_hand && held->stack_captured &&
            held->item_icon_returned && held->item_geometry_returned && selected && hud != NULL &&
            hud->returned && hud->source_pc == 2101 && hud->health == 20 && hud->selected == 0 &&
            hud->item_slots == (bow_scene->remaining_ammo > 0 ? 2u : 1u) &&
            hud->empty_slots == (bow_scene->remaining_ammo > 0 ? 7u : 8u)) {
            drawn = true;
            break;
        }
        CHECK(bed_frame(f) == 0);
    }
    CHECK(drawn && f->state.world_frame != NULL && f->state.world_frame->returned &&
          f->state.hud != NULL && f->state.hud->returned && f->state.world_tick_returns > 0 &&
          f->state.random_chunk_calls > 0 && bow_scene->valid &&
          bow_scene->arrow_seen == (bow_scene->initial_ammo > 0));
    mc_world_runtime *world = bow_scene->world;
    CHECK(world->fields.b == world->entity_membership.list &&
          world->fields.b->count == world->entity_membership.count);
    size_t players = 0, arrows = 0, others = 0;
    for (size_t i = 0; i < world->fields.b->count; ++i) {
        mc_entity *entity = (mc_entity *)world->fields.b->items[i];
        CHECK(entity != NULL && entity == world->entity_membership.entries[i] &&
              entity->base.world == world && entity->classes == f->app->entities &&
              entity->phase == MC_ENTITY_READY);
        for (size_t j = 0; j < i; ++j)
            CHECK(world->fields.b->items[j] != entity);
        if (entity == bow_scene->player)
            ++players;
        else if (mc_entity_is_kind(entity, MC_ENTITY_CLASS_KIND_ARROW)) {
            ++arrows;
            CHECK(entity == bow_scene->arrow);
        } else {
            ++others;
            mc_entity_class_literal_view kind;
            CHECK(mc_entity_class_literal_inspect(entity->class_literal, &kind) == MC_ENTITY_OK &&
                  kind.client_name != NULL);
            printf("BOW_SHOT_OTHER profile=%s kind=%d class=%s actor=%" PRIxPTR
                   " position=%a,%a,%a\n",
                   bow_scene->profile, (int)kind.kind, kind.client_name, (uintptr_t)entity,
                   entity->base.x, entity->base.y, entity->base.z);
        }
    }
    printf("BOW_SHOT_CENSUS profile=%s players=%zu arrows=%zu others=%zu membership-unique=1\n",
           bow_scene->profile, players, arrows, others);
    CHECK(players == 1 && arrows == (bow_scene->initial_ammo > 0 ? 1u : 0u));
    if (bow_scene->initial_ammo > 0) {
        mc_arrow_state state;
        CHECK(bow_scene->arrow != NULL && mc_arrow_inspect(bow_scene->arrow, &state) &&
              state.fields.c == bow_scene->player && state.fields.a &&
              state.constructor_pc == 289 && bow_scene->arrow->storage_source == NULL &&
              bow_scene->arrow->base.bF && !bow_scene->arrow->base.be);
        mc_chunk_state *chunk_state = NULL;
        CHECK(mc_world_runtime_get(bow_scene->world, bow_scene->arrow->base.bG,
                                   bow_scene->arrow->base.bI,
                                   &chunk_state) == MC_CHUNK_ACQUIRE_OK &&
              chunk_state != NULL && !chunk_state->blank);
        mc_world_chunk *chunk =
            mc_world_store_chunk_object(bow_scene->world->fields.w, chunk_state);
        mc_world_chunk_fields fields;
        const mc_world_chunk_entity_list *slice = NULL;
        size_t count = 0, found = 0;
        CHECK(chunk != NULL && mc_world_chunk_fields_get(chunk, &fields) == MC_WORLD_STORAGE_OK &&
              fields.d == bow_scene->world &&
              mc_world_chunk_slice_at(fields.m, (size_t)bow_scene->arrow->base.bH, &slice) ==
                  MC_WORLD_STORAGE_OK &&
              mc_world_chunk_entity_count(slice, &count) == MC_WORLD_STORAGE_OK);
        for (size_t i = 0; i < count; ++i) {
            mc_entity *entry = NULL;
            CHECK(mc_world_chunk_entity_at(slice, i, &entry) == MC_WORLD_STORAGE_OK);
            if (entry == bow_scene->arrow)
                ++found;
        }
        CHECK(found == 1);
    } else
        CHECK(bow_scene->arrow == NULL);
    CHECK(bow_picture(f, "bow-fired.png") == 0);
    printf("BOW_SHOT_RETURN profile=%s bow-count=1 bow-damage=0 same-Bow=1 "
           "ammo=%d arrows=%d constructed=%d published=%d owner-is-Player=%d "
           "source-px=1013 source-uq=2101 HUD=1 held=1\n",
           bow_scene->profile, bow_scene->remaining_ammo, bow_scene->initial_ammo > 0,
           bow_scene->initial_ammo > 0, bow_scene->initial_ammo > 0, bow_scene->initial_ammo > 0);
    return 0;
}

/* Passive independent serialization of the same live Player Arrow. */
static int bow_nbt(mc_entity *entity, const char *name) {
    int result = 1;
    bool serialized = false;
    mc_entity_nbt_error *error = calloc(1, sizeof(*error));
    mc_nbt_tree *tree = NULL;
    uint8_t *wire = NULL;
    char path[8192];
    if (error == NULL ||
        mc_entity_save_nbt(entity, NULL, &serialized, &tree, error) != MC_ENTITY_NBT_OK ||
        !serialized)
        goto cleanup;
    mc_nbt_limits limits = mc_nbt_default_limits();
    limits.max_output_bytes = 1048576;
    size_t bytes = 0, written = 0;
    mc_nbt_error failure;
    if (mc_nbt_measure(mc_nbt_tree_root(tree), &limits, &bytes, &failure) != MC_NBT_OK ||
        bytes > 1048576 || (wire = malloc(bytes)) == NULL ||
        mc_nbt_write(mc_nbt_tree_root(tree), &limits, wire, bytes, &written, &failure) !=
            MC_NBT_OK ||
        written != bytes || bed_path(name, path) != 0 || !SDL_SaveFile(path, wire, bytes))
        goto cleanup;
    result = 0;
cleanup:
    free(wire);
    mc_nbt_tree_free(tree);
    free(error);
    return result;
}

static int bow_pause_save(fixture *f) {
    bed_scene->phase = "SDK-Escape";
    mc_client_screen_transition_state transitions;
    mc_client_world_load_state load;
    CHECK(repeat_focus_state(f, bed_scene->phase) == 0 &&
          mc_client_screen_transitions_inspect(f->app->screen_transitions, &transitions) &&
          transitions.world_load != NULL &&
          mc_client_world_load_inspect(transitions.world_load, &load) && load.source_returned &&
          load.world == bow_scene->world && load.player == bow_scene->player);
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
          bow_inventory(f, bow_scene->remaining_ammo, false) == 0 &&
          bow_picture(f, "bow-paused.png") == 0 &&
          bed_player_nbt(f, "bow-player-paused.nbt") == 0 &&
          (bow_scene->initial_ammo == 0 || bow_nbt(bow_scene->arrow, "bow-arrow-paused.nbt") == 0));
    printf("BOW_SHOT_PAUSE profile=%s escape-sdk=1 source-pause=1 keyboard-drained=1 "
           "simulation-paused=1 health=20 ammo=%d\n",
           bow_scene->profile, bow_scene->remaining_ammo);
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
    CHECK(load.world == bow_scene->world && load.player == bow_scene->player &&
          load.leave.calls == 1 && load.leave.started && load.leave.source_returned &&
          !load.leave.failed && load.leave.pc == 366 && load.leave.i_cleared &&
          load.leave.f_cleared && load.leave.h_cleared && load.leave.failure != NULL &&
          load.leave.failure->status == MC_CLIENT_WORLD_LOAD_OK && load.leave.saving != NULL &&
          load.leave.saving->status == MC_CHUNK_LIFECYCLE_OK && f->app->i == NULL &&
          f->app->h == NULL && f->app->active_world == NULL && f->app->r != NULL &&
          f->app->r != pause && f->app->r->kind == MC_CLIENT_SCREEN_MAIN_MENU &&
          transitions.screens == screens_before + 2 && bed_native_focus(f) == 0 &&
          bed_frame(f) == 0 && f->app->active_world == NULL &&
          f->app->r->kind == MC_CLIENT_SCREEN_MAIN_MENU && bow_picture(f, "bow-title.png") == 0);
    printf("BOW_SHOT_SAVE profile=%s button-id=1 source-leave=366 saved-Player=1 saved-Arrow=%d "
           "new-title=1\n",
           bow_scene->profile, bow_scene->initial_ammo > 0);
    return 0;
}

static int bow_run(fixture *f) {
    bed_scene->phase = "loading";
    CHECK(bow_monitor(f) == 0 && repeat_statistics_controls(f, true) == 0 &&
          mc_client_menu_loop_create(f->bootstrap, &f->loop) &&
          mc_client_menu_loop_inspect(f->loop, &f->state) && ticks(f, 2) == 0 &&
          bed_choose(f) == 0 && bow_loaded(f) == 0);
    bed_scene->phase = "SDK-Bow-right-tap";
    CHECK(bow_tap(f) == 0 && bow_returned(f) == 0 && bow_pause_save(f) == 0);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 4 || (strcmp(argv[2], "shot") != 0 && strcmp(argv[2], "empty") != 0))
        return 2;
    (void)setvbuf(stdout, NULL, _IONBF, 0);
    fixture *f = calloc(1, sizeof(*f));
    if (f == NULL)
        return 2;
    bed_placement_work scene = {
        .directory = argv[3], .phase = "bootstrap", .deadline = SDL_GetTicks() + 210000};
    bow_work work = {.fixture = f,
                     .profile = argv[2],
                     .valid = true,
                     .initial_ammo = strcmp(argv[2], "shot") == 0 ? 2 : 0,
                     .remaining_ammo = strcmp(argv[2], "shot") == 0 ? 1 : 0};
    bed_scene = &scene;
    bow_scene = &work;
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
            result = bow_run(f);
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
        printf("BOW_SHOT_FINISH cleanup=1 windows-absent=1 checks=%u\n", checks);
    bow_scene = NULL;
    bed_scene = NULL;
    free(f);
    return result;
}
