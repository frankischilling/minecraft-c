/* Authored saved Slime/Player scenes, ordinary Timer/nearby pickup ticks,
 * returned World/HUD, and SDK Escape/Save and Quit. No direct hurt or tick. */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include "client/runtime/menu_loop.h"
static bool slime_observed_frame(mc_client_menu_loop *);
#define mc_client_menu_loop_frame slime_observed_frame
#define MC_BED_PLACEMENT_ENTRY mc_slime_contact_included_bed_main
#include "test_bed_placement.c"
#undef MC_BED_PLACEMENT_ENTRY
#undef mc_client_menu_loop_frame
#include "mc/entity/nbt/factory.h"

typedef struct slime_work {
    fixture *fixture;
    const char *profile;
    int32_t size, health, paused_statistic;
    mc_world_runtime *world;
    mc_entity *player, *slime; /* Borrowed only while the loaded World owns them. */
    bool geometry_seen, eligible_seen, damage_seen;
    uintptr_t geometry_actor, geometry_player;
    float geometry_distance;
    int32_t hit_resistance, hit_previous_health, hit_max_hurt;
    double actor_position[3], player_position[3];
    double actor_box[6], player_box[6];
} slime_work;

static slime_work *slime_scene;

/* Test-only observation around the unchanged ordinary frame. These reads do
 * not enter a callback, run source getters, alter positions or consume Random.
 * The original comparison tests the individual UW milestones separately. */
static void slime_observe_geometry(fixture *f) {
    mc_world_runtime *world = f->app->active_world;
    mc_entity *player = f->app->h;
    if (world == NULL || player == NULL || player->bounds == NULL || world->fields.b == NULL)
        return;
    for (size_t i = 0; i < world->fields.b->count; ++i) {
        mc_entity *actor = (mc_entity *)world->fields.b->items[i];
        if (actor == NULL || actor->bounds == NULL ||
            !mc_entity_is_kind(actor, MC_ENTITY_CLASS_KIND_SLIME))
            continue;
        const mc_entity_bounds *a = actor->bounds, *p = player->bounds;
        if (a->max_x > p->min_x - 1.0 && a->min_x < p->max_x + 1.0 && a->max_y > p->min_y &&
            a->min_y < p->max_y && a->max_z > p->min_z - 1.0 && a->min_z < p->max_z + 1.0) {
            const float dx = at_narrow(at_sub(player->base.x, actor->base.x));
            const float dy = at_narrow(at_sub(player->base.y, actor->base.y));
            const float dz = at_narrow(at_sub(player->base.z, actor->base.z));
            const float distance = at_root(
                at_widen(at_fadd(at_fadd(at_fmul(dx, dx), at_fmul(dy, dy)), at_fmul(dz, dz))));
            if (!slime_scene->geometry_seen) {
                slime_scene->geometry_actor = (uintptr_t)actor;
                slime_scene->geometry_player = (uintptr_t)player;
                slime_scene->geometry_distance = distance;
                const double aa[] = {actor->base.x, actor->base.y, actor->base.z};
                const double pp[] = {player->base.x, player->base.y, player->base.z};
                memcpy(slime_scene->actor_position, aa, sizeof(aa));
                memcpy(slime_scene->player_position, pp, sizeof(pp));
                const double ab[] = {a->min_x, a->min_y, a->min_z, a->max_x, a->max_y, a->max_z};
                const double pb[] = {p->min_x, p->min_y, p->min_z, p->max_x, p->max_y, p->max_z};
                memcpy(slime_scene->actor_box, ab, sizeof(ab));
                memcpy(slime_scene->player_box, pb, sizeof(pb));
                slime_scene->geometry_seen = true;
            }
            if (at_widen(distance) < at_mul(.6, (double)slime_scene->size))
                slime_scene->eligible_seen = true;
        }
    }
    mc_local_player_snapshot snapshot;
    if (slime_scene->health == 18 && !slime_scene->damage_seen &&
        mc_local_player_get_snapshot(player, &snapshot) == MC_ENTITY_OK &&
        snapshot.living.Y == 18) {
        slime_scene->damage_seen = true;
        slime_scene->hit_resistance = player->base.by;
        slime_scene->hit_previous_health = snapshot.living.Z;
        slime_scene->hit_max_hurt = snapshot.living.ab;
    }
}

static bool slime_observed_frame(mc_client_menu_loop *loop) {
    slime_work *work = slime_scene;
    if (work != NULL && work->fixture != NULL && work->fixture->loop == loop)
        slime_observe_geometry(work->fixture);
    const bool returned = mc_client_menu_loop_frame(loop);
    if (work != NULL && work->fixture != NULL && work->fixture->loop == loop) {
        slime_observe_geometry(work->fixture);
        if (!returned) {
            mc_client_menu_loop_inspect(loop, &work->fixture->state);
            creature_tick_diagnostics(work->fixture);
        }
    }
    return returned;
}

static int slime_monitor(fixture *f) {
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
        printf("SLIME_CONTACT_MONITOR window=%s x=%d y=%d width=%d height=%d target=%s\n",
               i == 0 ? "frame" : "canvas", wx, wy, ww, wh, bounds);
    }
    return 0;
}

static int slime_player(fixture *f, int32_t health, int32_t *statistic) {
    mc_local_player_snapshot player;
    mc_inventory_player_state inventory;
    mc_registry_statistic_view statistics;
    int32_t taken = -1;
    CHECK(mc_local_player_get_snapshot(f->app->h, &player) == MC_ENTITY_OK &&
          player.living.Y == health && !player.player.u && player.player.private_a == 0 &&
          player.player.v == NULL && player.player.private_b == NULL &&
          mc_inventory_player_read_state(player.player.c, &inventory) && inventory.selected == 0 &&
          inventory.cursor == NULL && inventory.main_slots != NULL &&
          inventory.armor_slots != NULL &&
          mc_registry_classes_inspect_statistics(f->app->registry, &statistics, NULL) ==
              MC_REGISTRY_OK &&
          statistics.named != NULL && statistics.named[18] != NULL &&
          mc_statistic_fields_get(statistics.named[18]) != NULL &&
          mc_statistic_fields_get(statistics.named[18])->e == 2021 &&
          mc_client_stats_writer_value(f->app->stats_writer, statistics.named[18], &taken, NULL) ==
              MC_CLIENT_STATS_OK &&
          taken >= 0);
    *statistic = taken;
    CHECK(health == 18 ? (taken >= 2 && taken % 2 == 0) : taken == 0);
    for (size_t i = 0; i < 36; ++i)
        CHECK(inventory.main_slots[i] == NULL);
    for (size_t i = 0; i < 4; ++i)
        CHECK(inventory.armor_slots[i] == NULL);
    return 0;
}

static int slime_loaded(fixture *f) {
    mc_world_runtime *world = f->app->active_world;
    mc_entity *found = NULL;
    CHECK(world != NULL && world->fields.b != NULL && world->fields.b->items != NULL &&
          world->fields.b->count == 2 && f->app->h != NULL && f->app->i == f->app->h &&
          !world->fields.B && world->fields.q == 2 && world->fields.N);
    for (size_t i = 0; i < world->fields.b->count; ++i) {
        mc_entity *entity = (mc_entity *)world->fields.b->items[i];
        CHECK(entity != NULL && entity->base.world == world && entity->classes == f->app->entities);
        if (entity == f->app->h)
            continue;
        mc_mob_state mob;
        CHECK(found == NULL && mc_mob_inspect(entity, &mob) &&
              mob.kind == MC_ENTITY_CLASS_KIND_SLIME && mob.phase == MC_ENTITY_READY &&
              mob.watcher_16_present && mob.watcher_16_type == 0 &&
              mob.watcher_16 == slime_scene->size &&
              mob.living.Y == slime_scene->size * slime_scene->size &&
              entity->storage_source != NULL && !entity->base.be);
        found = entity;
    }
    CHECK(found != NULL);
    slime_scene->world = world;
    slime_scene->player = f->app->h;
    slime_scene->slime = found;
    printf("SLIME_CONTACT_LOAD profile=%s saved-NBT=1 canonical=uw size=%d "
           "same-world-and-classes=1 single-target=1\n",
           slime_scene->profile, slime_scene->size);
    return 0;
}

static int slime_picture(fixture *f, const char *name) {
    char path[8192];
    CHECK(bed_path(name, path) == 0 && capture(f, path) == 0);
    return 0;
}

static int slime_contact_frame(fixture *f) {
    bed_scene->phase = "ordinary-Slime-contact";
    for (size_t i = 0; i < 256 && SDL_GetTicks() < bed_scene->deadline; ++i) {
        mc_local_player_snapshot player;
        CHECK(f->app->active_world == slime_scene->world && f->app->h == slime_scene->player &&
              f->app->i == f->app->h && repeat_focus_state(f, bed_scene->phase) == 0 &&
              mc_local_player_get_snapshot(f->app->h, &player) == MC_ENTITY_OK &&
              player.living.Y >= slime_scene->health);
        const mc_client_world_frame_state *draw = f->state.world_frame;
        const mc_client_gui_ingame_draw_state *hud = f->state.hud;
        if (player.living.Y == slime_scene->health && slime_scene->slime->base.bt >= 3 &&
            slime_scene->geometry_seen && draw != NULL && draw->returned &&
            draw->camera == slime_scene->player && draw->world == slime_scene->world &&
            draw->terrain_returned && draw->updates_returned && draw->source_pc == 1013 &&
            draw->terrain_count > 0 && hud != NULL && hud->returned && hud->source_pc == 2101 &&
            hud->hotbar_returned && hud->slots_returned && hud->chat_returned &&
            hud->health == slime_scene->health && hud->selected == 0 && hud->item_slots == 0 &&
            hud->empty_slots == 9) {
            int32_t statistic;
            CHECK(slime_player(f, slime_scene->health, &statistic) == 0 &&
                  slime_scene->geometry_actor == (uintptr_t)slime_scene->slime &&
                  slime_scene->geometry_player == (uintptr_t)slime_scene->player &&
                  (slime_scene->health != 18 ||
                   (slime_scene->damage_seen && slime_scene->eligible_seen &&
                    slime_scene->hit_resistance > 0 && slime_scene->hit_resistance <= 20 &&
                    slime_scene->hit_previous_health == 20 && slime_scene->hit_max_hurt == 10)) &&
                  (strcmp(slime_scene->profile, "distant") != 0 ||
                   (!slime_scene->eligible_seen &&
                    at_widen(slime_scene->geometry_distance) >= at_mul(.6, 2.0))) &&
                  f->state.gameplay_left_clicks == 0 && f->state.gameplay_right_clicks == 0 &&
                  f->state.gameplay_mining_starts == 0 && f->state.gameplay_block_uses == 0 &&
                  f->state.gameplay_air_uses == 0 && f->state.world_tick_returns > 0 &&
                  f->state.random_chunk_calls > 0 && f->state.random_display_calls > 0 &&
                  slime_picture(f, "slime-contact.png") == 0);
            printf("SLIME_CONTACT_GEOMETRY profile=%s actor=%" PRIxPTR " player=%" PRIxPTR
                   " size=%d nearby=1 distance=%a distance-eligible-seen=%d "
                   "actor-position=%a,%a,%a player-position=%a,%a,%a "
                   "actor-box=%a,%a,%a,%a,%a,%a player-box=%a,%a,%a,%a,%a,%a\n",
                   slime_scene->profile, slime_scene->geometry_actor, slime_scene->geometry_player,
                   slime_scene->size, (double)slime_scene->geometry_distance,
                   (int)slime_scene->eligible_seen, slime_scene->actor_position[0],
                   slime_scene->actor_position[1], slime_scene->actor_position[2],
                   slime_scene->player_position[0], slime_scene->player_position[1],
                   slime_scene->player_position[2], slime_scene->actor_box[0],
                   slime_scene->actor_box[1], slime_scene->actor_box[2], slime_scene->actor_box[3],
                   slime_scene->actor_box[4], slime_scene->actor_box[5], slime_scene->player_box[0],
                   slime_scene->player_box[1], slime_scene->player_box[2],
                   slime_scene->player_box[3], slime_scene->player_box[4],
                   slime_scene->player_box[5]);
            printf("SLIME_CONTACT_FRAME profile=%s health-before=20 health=%d statistic2021=%d "
                   "actor-ticks=%d resistance=%d previous-health=%d max-hurt=%d "
                   "terrain=1 HUD=1 empty-slots=9 source-px=1013 source-uq=2101\n",
                   slime_scene->profile, slime_scene->health, statistic,
                   slime_scene->slime->base.bt, slime_scene->hit_resistance,
                   slime_scene->hit_previous_health, slime_scene->hit_max_hurt);
            return 0;
        }
        CHECK(bed_frame(f) == 0);
    }
    fprintf(stderr, "SLIME_CONTACT_FAILURE profile=%s geometry=%d eligible=%d damage=%d\n",
            slime_scene->profile, (int)slime_scene->geometry_seen, (int)slime_scene->eligible_seen,
            (int)slime_scene->damage_seen);
    return 1;
}

/* Passive independent serialization of the same genuine saved NPC. */
static int slime_nbt(mc_entity *entity, const char *name) {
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

static int slime_pause_save(fixture *f) {
    bed_scene->phase = "SDK-Escape";
    mc_client_screen_transition_state transitions;
    mc_client_world_load_state load;
    CHECK(repeat_focus_state(f, bed_scene->phase) == 0 &&
          mc_client_screen_transitions_inspect(f->app->screen_transitions, &transitions) &&
          transitions.world_load != NULL &&
          mc_client_world_load_inspect(transitions.world_load, &load) && load.source_returned &&
          load.world == slime_scene->world && load.player == slime_scene->player);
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
          slime_player(f, slime_scene->health, &slime_scene->paused_statistic) == 0 &&
          slime_picture(f, "slime-paused.png") == 0 &&
          bed_player_nbt(f, "slime-player-paused.nbt") == 0 &&
          slime_nbt(slime_scene->slime, "slime-npc-paused.nbt") == 0);
    printf("SLIME_CONTACT_PAUSE profile=%s escape-sdk=1 source-pause=1 keyboard-drained=1 "
           "simulation-paused=1 health=%d statistic2021=%d\n",
           slime_scene->profile, slime_scene->health, slime_scene->paused_statistic);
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
    CHECK(load.world == slime_scene->world && load.player == slime_scene->player &&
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
          slime_picture(f, "slime-title.png") == 0);
    puts("SLIME_CONTACT_SAVE button-id=1 source-leave=366 saved-Player=1 saved-Slime=1 "
         "new-title=1");
    return 0;
}

static int slime_run(fixture *f) {
    bed_scene->phase = "loading";
    CHECK(slime_monitor(f) == 0 && repeat_statistics_controls(f, true) == 0 &&
          mc_client_menu_loop_create(f->bootstrap, &f->loop) &&
          mc_client_menu_loop_inspect(f->loop, &f->state) && ticks(f, 2) == 0);
    printf("SLIME_CONTACT_INPUTS profile=%s chunks=289 glowstone-y=63 saved-Slime=1 "
           "difficulty=2 player-health=20 size=%d armor=0 pre-bootstrap-only=1\n",
           slime_scene->profile, slime_scene->size);
    CHECK(bed_choose(f) == 0 && slime_loaded(f) == 0 && slime_contact_frame(f) == 0 &&
          slime_pause_save(f) == 0);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 4 || (strcmp(argv[2], "harmless") != 0 && strcmp(argv[2], "harmful") != 0 &&
                      strcmp(argv[2], "distant") != 0))
        return 2;
    (void)setvbuf(stdout, NULL, _IONBF, 0);
    fixture *f = calloc(1, sizeof(*f));
    if (f == NULL)
        return 2;
    bed_placement_work scene = {
        .directory = argv[3], .phase = "bootstrap", .deadline = SDL_GetTicks() + 210000};
    slime_work work = {.fixture = f,
                       .profile = argv[2],
                       .size = strcmp(argv[2], "harmless") == 0 ? 1 : 2,
                       .health = strcmp(argv[2], "harmful") == 0 ? 18 : 20};
    bed_scene = &scene;
    slime_scene = &work;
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
            result = slime_run(f);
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
        printf("SLIME_CONTACT_FINISH cleanup=1 windows-absent=1 checks=%u\n", checks);
    slime_scene = NULL;
    bed_scene = NULL;
    free(f);
    return result;
}
