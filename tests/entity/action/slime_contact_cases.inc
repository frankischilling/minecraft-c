/* Authored UW.b operands over the action test's actual GAME owners. */
#include "../../../src/client/application_state.h"
#include "mc/client/statistics/writer.h"
#include "mc/entity/mob/tick.h"
#include "mc/world/runtime/world_access.h"

typedef struct sc_sound {
    char name[48];
    double position[3];
    float volume, pitch;
} sc_sound;

typedef struct sc_observer {
    mc_entity *slime;
    mc_entity *player;
    const mc_player_action_context *context;
    int mode;
    sc_sound sounds[4];
    size_t count;
    bool bad;
    bool reenter, reentered;
} sc_observer;

static mc_world_storage_status sc_sound_call(void *context, mc_world_runtime *world,
                                             const mc_registry_string *name, double x, double y,
                                             double z, float volume, float pitch,
                                             mc_world_storage_error *error) {
    sc_observer *observer = context;
    (void)world;
    mc_registry_string_view view;
    if (!mc_registry_string_read(name, &view) || view.length >= 48 || observer->count >= 4) {
        observer->bad = true;
        return MC_WORLD_STORAGE_UNSUPPORTED_STATE;
    }
    sc_sound *sound = &observer->sounds[observer->count++];
    for (size_t i = 0; i < view.length; ++i)
        sound->name[i] = (char)view.units[i];
    sound->name[view.length] = '\0';
    sound->position[0] = x;
    sound->position[1] = y;
    sound->position[2] = z;
    sound->volume = volume;
    sound->pitch = pitch;
    if (observer->reenter && !observer->reentered) {
        observer->reentered = true;
        mc_player_action_error *nested = malloc(sizeof(*nested));
        if (nested == NULL) {
            observer->bad = true;
            return MC_WORLD_STORAGE_UNSUPPORTED_STATE;
        }
        mc_player_action_error_init(nested);
        if (mc_action_pickup_context(observer->slime, observer->player, observer->context,
                                     nested) ||
            nested->status != MC_ENTITY_BUSY || nested->slime_contact.producer != NULL ||
            observer->slime->mob->pending_contact != NULL || !mc_player_action_error_retire(nested))
            observer->bad = true;
        free(nested);
    }
    if (!strcmp(sound->name, "random.hurt") && observer->mode == 16)
        observer->slime->base.world = NULL;
    if ((observer->mode == 9 && !strcmp(sound->name, "mob.slimeattack")) ||
        (observer->mode == 17 && !strcmp(sound->name, "random.hurt"))) {
        *error = (mc_world_storage_error){MC_WORLD_STORAGE_IO_ERROR,
                                          "authored Slime contact sound adapter failure", 0};
        return MC_WORLD_STORAGE_IO_ERROR;
    }
    return MC_WORLD_STORAGE_OK;
}

static mc_client_stats_status sc_quiet(void *context, const mc_client_stats_diagnostic *event) {
    (void)context;
    (void)event;
    return MC_CLIENT_STATS_OK;
}

static void sc_random(const mc_java_random *random) {
    if (random == NULL) {
        fputs("null", stdout);
        return;
    }
    printf("[\"%016" PRIx64 "\",%s,\"%016" PRIx64 "\"]", random->state,
           random->have_next_next_gaussian ? "true" : "false",
           movement_double_bits(random->next_next_gaussian));
}

static void sc_entity(const mc_entity *entity, mc_world_runtime *world) {
    const double position[] = {entity->base.x, entity->base.y, entity->base.z};
    const double motion[] = {entity->base.velocity_x, entity->base.velocity_y,
                             entity->base.velocity_z};
    const double bounds[] = {entity->bounds->min_x, entity->bounds->min_y, entity->bounds->min_z,
                             entity->bounds->max_x, entity->bounds->max_y, entity->bounds->max_z};
    fputs("{\"position\":[", stdout);
    for (size_t i = 0; i < COUNT(position); ++i)
        printf("%s\"%016" PRIx64 "\"", i ? "," : "", movement_double_bits(position[i]));
    fputs("],\"motion\":[", stdout);
    for (size_t i = 0; i < COUNT(motion); ++i)
        printf("%s\"%016" PRIx64 "\"", i ? "," : "", movement_double_bits(motion[i]));
    fputs("],\"bounds\":[", stdout);
    for (size_t i = 0; i < COUNT(bounds); ++i)
        printf("%s\"%016" PRIx64 "\"", i ? "," : "", movement_double_bits(bounds[i]));
    printf("],\"world_same\":%s,\"removed\":%s,\"attacked\":%s,\"random\":",
           entity->base.world == world ? "true" : "false", entity->base.be ? "true" : "false",
           entity->base.bb ? "true" : "false");
    sc_random(entity->random);
    putchar('}');
}

static bool sc_state(fixture *f, mc_entity *p, mc_entity *slime, const sc_observer *observer,
                     mc_client_stats_writer *writer, const mc_statistic *damage) {
    bool ok = false;
    int32_t statistic;
    CHECK(mc_client_stats_writer_value(writer, damage, &statistic, NULL) == MC_CLIENT_STATS_OK);
    const mc_living_entity_fields *v = &p->local_player->fields.living;
    fputs("{\"slime\":", stdout);
    sc_entity(slime, f->worlds[0]);
    fputs(",\"player\":", stdout);
    sc_entity(p, f->worlds[0]);
    printf(",\"health\":%d,\"previous_health\":%d,\"hurt_resistance\":%d,\"hurt_time\":%d,"
           "\"hurt_maximum\":%d,\"previous_damage\":%d,\"idle\":%d,\"armor_remainder\":%d,"
           "\"damage_animation\":\"%08" PRIx32 "\",\"damage_yaw\":\"%08" PRIx32
           "\",\"limb\":\"%08" PRIx32 "\",\"stat2021\":%d,\"world_random\":",
           v->Y, v->Z, p->base.by, v->aa, v->ab, v->au, v->av,
           p->local_player->fields.player.private_bO, movement_float_bits(v->ac),
           movement_float_bits((float)v->ad), movement_float_bits(v->al), statistic);
    sc_random(f->worlds[0]->fields.r);
    printf(",\"remote\":%s,\"difficulty\":%d,\"sounds\":[",
           f->worlds[0]->fields.B ? "true" : "false", f->worlds[0]->fields.q);
    for (size_t i = 0; i < observer->count; ++i) {
        const sc_sound *sound = &observer->sounds[i];
        printf("%s{\"name\":\"%s\",\"position\":[\"%016" PRIx64 "\",\"%016" PRIx64
               "\",\"%016" PRIx64 "\"],\"volume\":\"%08" PRIx32 "\",\"pitch\":\"%08" PRIx32 "\"}",
               i ? "," : "", sound->name, movement_double_bits(sound->position[0]),
               movement_double_bits(sound->position[1]), movement_double_bits(sound->position[2]),
               movement_float_bits(sound->volume), movement_float_bits(sound->pitch));
    }
    fputs("]}", stdout);
    ok = !ferror(stdout);
cleanup:
    return ok;
}

static bool sc_lifecycle(fixture *f, mc_entity *p, mc_movement_input *input,
                         const mc_player_action_context *context) {
    bool ok = false;
    mc_entity *slime = NULL;
    mc_player_action_error *error = calloc(1, sizeof(*error));
    mc_player_action_error *passive = calloc(1, sizeof(*passive));
    mc_mob_tick_error *cleanup_error = calloc(1, sizeof(*cleanup_error));
    mc_world_runtime *const world = f->worlds[0];
    CHECK(error != NULL && passive != NULL && cleanup_error != NULL);
    for (size_t order = 0; order < 6; ++order) {
        const mc_entity_class_literal *literal = NULL;
        CHECK(reset_action(f, p, input) &&
              mc_entity_class_literal_get(f->entity_classes[0], MC_ENTITY_CLASS_KIND_SLIME,
                                          &literal) == MC_ENTITY_OK &&
              mc_mob_allocate(f->entity_classes[0], f->registry[0], literal, &slime, NULL) ==
                  MC_MOB_OK &&
              mc_mob_construct(slime, world, NULL) == MC_MOB_OK &&
              mc_mob_slime_set_size(slime, 2, NULL) == MC_MOB_OK &&
              mc_entity_set_position(slime, 9.0, 8, 8.5) == MC_ENTITY_OK);
        mc_player_action_error_init(error);
        const size_t player_holds = p->holds;
        p->base.world = NULL;
        const bool returned = mc_action_pickup_context(slime, p, context, error);
        p->base.world = world;
        const mc_entity_status primary = error->status;
        CHECK(!returned && primary == MC_ENTITY_STATE_ERROR && error->pickup_bytecode == 37 &&
              error->slime_contact.producer != NULL && error->slime_contact.failure != NULL &&
              slime->holds == 3 && p->holds == player_holds + 2);
        if (order == 0) {
            /* The diagnostic survives canonical cleanup and actual actor
             * destruction. Its retirement must not touch that actor again. */
            CHECK(mc_mob_tick_cleanup(slime, cleanup_error) == MC_ENTITY_OK && slime->holds == 1 &&
                  p->holds == player_holds && mc_mob_retire(&slime, NULL) == MC_MOB_OK &&
                  slime == NULL && error->slime_contact.failure->site.pc == 37);
        }
        if (order == 2) {
            const size_t holds = slime->holds;
            slime->holds = SIZE_MAX;
            const bool retired = mc_player_action_error_retire(error);
            slime->holds = holds;
            CHECK(!retired && error->slime_contact.cleanup_status == MC_ENTITY_LIMIT &&
                  error->status == primary && error->pickup_bytecode == 37 &&
                  error->slime_contact.producer != NULL);
        }
        if (order >= 3) {
            size_t holds = 0;
            if (order == 5) {
                holds = slime->holds;
                slime->holds = SIZE_MAX;
            }
            const mc_entity_status finished =
                mc_action_finish_with_child_output(error, order == 4 ? NULL : passive, false);
            if (order == 5)
                slime->holds = holds;
            CHECK(finished == primary && error->slime_contact.producer == NULL &&
                  error->slime_contact.failure == NULL);
            if (order != 4)
                CHECK(passive->slime_contact.producer == NULL &&
                      passive->slime_contact.failure == NULL &&
                      mc_player_action_error_retire(passive));
            if (order == 5)
                CHECK(slime->mob->pending_contact != NULL &&
                      mc_mob_tick_cleanup(slime, cleanup_error) == MC_ENTITY_OK);
        }
        CHECK(mc_player_action_error_retire(error) && mc_player_action_error_retire(error) &&
              p->holds == player_holds);
        if (slime != NULL)
            CHECK(slime->holds == 1 && slime->mob->pending_contact == NULL &&
                  mc_mob_retire(&slime, NULL) == MC_MOB_OK && slime == NULL);
    }
    ok = true;
cleanup:
    p->base.world = world;
    if (error != NULL)
        (void)mc_player_action_error_retire(error);
    mc_entity_release(slime);
    free(error);
    free(passive);
    free(cleanup_error);
    return ok;
}

static bool harmful_slime_contacts(fixture *f, mc_entity *p, mc_movement_input *input,
                                   mc_player_session_classes *sessions, const char *root) {
    bool ok = false, registered = false;
    mc_entity *slime = NULL;
    mc_math_classes *math = NULL;
    client_application *app = calloc(1, sizeof(*app));
    mc_player_action_error *error = calloc(1, sizeof(*error));
    mc_mob_tick_error *cleanup_error = calloc(1, sizeof(*cleanup_error));
    mc_player_session *session = NULL;
    mc_player_string *username = NULL;
    mc_client_stats_writer *writer = NULL;
    mc_world_access *access = NULL;
    sc_observer observer = {0};
    void *const prior_app = p->local_player->fields.minecraft;
    mc_world_runtime *const world = f->worlds[0];
    const uint16_t user[] = {'S', 'l', 'i', 'm', 'e', 'N', 'a', 't', 'i', 'v', 'e'};
    CHECK(app != NULL && error != NULL && cleanup_error != NULL &&
          mc_player_string_create(user, COUNT(user), &username) == MC_PLAYER_OK &&
          mc_player_session_create(sessions, username, NULL, &session, NULL) == MC_PLAYER_OK);
    mc_client_stats_options options = mc_client_stats_default_options();
    options.diagnostics.emit = sc_quiet;
    CHECK(mc_client_stats_writer_allocate(f->registry[0], &options, &writer, NULL) ==
              MC_CLIENT_STATS_OK &&
          mc_client_stats_writer_construct(writer, session, root, NULL, NULL) ==
              MC_CLIENT_STATS_OK &&
          mc_client_stats_writer_join(writer, NULL) == MC_CLIENT_STATS_OK &&
          mc_math_classes_create(SIZE_MAX, &math, NULL) == MC_MATH_CLASS_OK &&
          mc_math_classes_ensure(math, NULL) == MC_MATH_CLASS_OK);
    app->stats_writer = writer;
    p->local_player->fields.minecraft = app;
    const mc_entity_class_literal *literal = NULL;
    CHECK(mc_entity_class_literal_get(f->entity_classes[0], MC_ENTITY_CLASS_KIND_SLIME, &literal) ==
              MC_ENTITY_OK &&
          mc_mob_allocate(f->entity_classes[0], f->registry[0], literal, &slime, NULL) ==
              MC_MOB_OK &&
          mc_mob_construct(slime, world, NULL) == MC_MOB_OK);
    observer.slime = slime;
    const mc_world_access_callbacks callbacks = {.sound = sc_sound_call};
    CHECK(mc_world_access_create(&callbacks, &observer, &access, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(world, access, NULL) == MC_WORLD_STORAGE_OK);
    registered = true;
    const mc_player_action_context context = {.travel = {.code_registry = f->registry[0],
                                                         .trig = mc_math_classes_table(math),
                                                         .math = math}};
    observer.player = p;
    observer.context = &context;
    const mc_statistic *damage = f->registry[0]->statistics.named[18];

    static const struct {
        int size, mode, steps, health;
        double dx;
    } cases[] = {{0, 15, 1, 20, 1},         {1, 15, 1, 20, 1},   {2, 0, 1, 18, 1},
                 {4, 0, 1, 16, 1},          {2, 0, 1, 20, 1.2},  {2, 0, 1, 18, 1.1999999284744263},
                 {2, 0, 1, 20, 1.19999999}, {4, 0, 1, 20, 2.4},  {2, 0, 1, 20, 3},
                 {2, 1, 1, 20, 1},          {4, 1, 1, 20, 1},    {2, 2, 1, 20, 1},
                 {4, 3, 1, 18, 1},          {2, 4, 1, 0, 1},     {2, 5, 1, 20, 1},
                 {2, 6, 1, 18, 1},          {2, 7, 1, 18, 1},    {2, 8, 1, 18, 1},
                 {2, 9, 1, 18, 1},          {2, 10, 1, 20, 1},   {2, 11, 1, 20, 1},
                 {2, 12, 1, 20, 1},         {2, 13, 1, 18, 1},   {2, 0, 2, 18, 1},
                 {-128, 15, 1, 20, 1},      {256, 15, 1, 20, 1}, {257, 15, 1, 20, 1},
                 {2, 0, 1, 18, 0},          {16, 0, 1, 4, 1},    {2, 16, 1, 18, 1},
                 {2, 17, 1, 18, 1}};

    for (size_t i = 0; i < COUNT(cases); ++i) {
        CHECK(reset_action(f, p, input));
        int32_t old_stat;
        CHECK(mc_client_stats_writer_value(writer, damage, &old_stat, NULL) == MC_CLIENT_STATS_OK &&
              mc_client_stats_writer_increment(writer, damage, -old_stat, NULL) ==
                  MC_CLIENT_STATS_OK &&
              mc_mob_slime_set_size(slime, cases[i].size, NULL) == MC_MOB_OK &&
              mc_entity_set_size(p, .6f, 1.8f) == MC_ENTITY_OK);
        p->base.offset = 1.62f;
        CHECK(mc_entity_set_position(slime, 8.5, 65.5, 8.5) == MC_ENTITY_OK &&
              mc_entity_set_position(p, 8.5 + cases[i].dx, 65.5, 8.5) == MC_ENTITY_OK);
        mc_living_entity_fields *v = &p->local_player->fields.living;
        v->Z = 17;
        v->aa = 3;
        v->ab = 4;
        v->ac = 99;
        v->ad = 0;
        v->al = .25f;
        v->au = 0;
        v->av = 17;
        v->ah = false;
        p->local_player->fields.player.private_bO = 0;
        p->base.velocity_x = .25;
        p->base.velocity_y = -.375;
        p->base.velocity_z = .125;
        slime->base.velocity_x = slime->base.velocity_y = slime->base.velocity_z = 0;
        slime->base.bb = false;
        mc_java_random_reseed(p->random, 38);
        mc_java_random_reseed(slime->random, 73);
        mc_java_random_reseed(world->fields.r, 2468);
        atomic_store(&f->profile->math->state, UINT64_C(0x5deece66d));
        observer.mode = cases[i].mode;
        observer.count = 0;
        observer.bad = false;
        world->fields.q = 2;
        if (observer.mode == 1)
            for (int z = 0; z < 16; ++z)
                for (int y = 64; y < 70; ++y)
                    f->states[0]->data->blocks[boxes_index(9, y, z)] = 1;
        if (observer.mode == 2 || observer.mode == 3) {
            p->base.by = 20;
            v->au = 2;
        }
        if (observer.mode == 4)
            v->Y = 0;
        if (observer.mode == 5)
            world->fields.B = true;
        if (observer.mode == 6)
            world->fields.q = 0;
        if (observer.mode == 7)
            world->fields.q = 3;
        mc_java_random *const slime_random = slime->random, *const player_random = p->random;
        if (observer.mode == 8)
            slime->random = NULL;
        if (observer.mode == 13)
            p->random = NULL;
        if (observer.mode == 10 || observer.mode == 15)
            slime->base.world = NULL;
        if (observer.mode == 12)
            p->base.world = NULL;
        for (int step = 0; step < cases[i].steps; ++step) {
            mc_player_action_error_init(error);
            if (slime_reference) {
                printf("SLIME_HARMFUL {\"case\":%zu,\"step\":%d,\"before\":", i, step);
                CHECK(sc_state(f, p, slime, &observer, writer, damage));
            }
            const bool returned = mc_action_pickup_context(
                slime, observer.mode == 11 || observer.mode == 15 ? NULL : p, &context, error);
            if (slime_reference) {
                const mc_mob_tick_error *failure = error->slime_contact.failure;
                printf(
                    ",\"returned\":%s,\"status\":%d,\"uw_pc\":%u,\"exception\":\"%s\",\"after\":",
                    returned ? "true" : "false", (int)error->status, error->pickup_bytecode,
                    returned                               ? "NONE"
                    : failure && failure->source_exception ? failure->exception_class
                                                           : "IO");
                CHECK(sc_state(f, p, slime, &observer, writer, damage));
                fputs("}\n", stdout);
            }
            const bool expected_failure = (i >= 17 && i <= 22) || i == 29 || i == 30;
            if (returned == expected_failure || v->Y != cases[i].health)
                fprintf(stderr, "Slime case%zu step%d returned%d health%d status%d %s uw%u\n", i,
                        step, returned, v->Y, (int)error->status,
                        error->operation ? error->operation : "-", error->pickup_bytecode);
            CHECK(returned != expected_failure && v->Y == cases[i].health && !observer.bad);
            if (i == 2 || i == 3 || i == 5 || i == 15 || i == 16 || i == 27 || i == 28)
                CHECK(error->slime_contact.hurt_result && error->slime_contact.random_calls == 2 &&
                      error->slime_contact.sound_returned &&
                      slime->random->state == UINT64_C(0x7885e1d5b37e) &&
                      movement_float_bits(error->slime_contact.pitch) == UINT32_C(0x3f867e3a));
            if (!returned) {
                CHECK(error->child_kind == MC_PLAYER_ACTION_CHILD_SLIME_CONTACT &&
                      error->slime_contact.failure != NULL && slime->mob->pending_contact != NULL);
                if (i % 2 == 0)
                    CHECK(mc_mob_tick_cleanup(slime, cleanup_error) == MC_ENTITY_OK &&
                          slime->mob->pending_contact == NULL);
            }
            CHECK(mc_player_action_error_retire(error) && mc_player_action_error_retire(error) &&
                  slime->mob->pending_contact == NULL && world->active_calls == 0 &&
                  world->local_leases == 0);
        }
        slime->random = slime_random;
        p->random = player_random;
        slime->base.world = world;
        p->base.world = world;
    }
    CHECK(reset_action(f, p, input) && mc_mob_slime_set_size(slime, 2, NULL) == MC_MOB_OK &&
          mc_entity_set_position(slime, 9.0, 8, 8.5) == MC_ENTITY_OK);
    observer.mode = 0;
    observer.count = 0;
    observer.reenter = true;
    observer.reentered = false;
    mc_player_action_error_init(error);
    CHECK(mc_action_pickup_context(slime, p, &context, error) && observer.reentered &&
          !observer.bad && p->local_player->fields.living.Y == 18 &&
          slime->mob->pending_contact == NULL && mc_player_action_error_retire(error));
    observer.reenter = false;
    /* The actual GS.o loop reaches UW through ordinary World publication,
     * after its real input/travel/push prefix. */
    bool publication_removed = false, inserted = false;
    CHECK(mc_world_runtime_remove_world_access(world, access, &publication_removed, NULL) ==
              MC_WORLD_STORAGE_OK &&
          publication_removed);
    registered = false;
    CHECK(mc_world_runtime_insert_entity(world, slime, &inserted, NULL) == MC_WORLD_STORAGE_OK &&
          inserted &&
          mc_world_runtime_add_world_access(world, access, NULL) == MC_WORLD_STORAGE_OK);
    registered = true;
    CHECK(reset_action(f, p, input) && mc_entity_set_position(slime, 9.0, 8, 8.5) == MC_ENTITY_OK);
    observer.count = 0;
    const mc_entity_status ordinary = mc_player_action(p, &context, NULL, error);
    if (ordinary != MC_ENTITY_OK)
        fprintf(stderr, "Published Slime action status%d %s gs%u uw%u\n", (int)ordinary,
                error->operation ? error->operation : "-", error->player_bytecode,
                error->pickup_bytecode);
    CHECK(ordinary == MC_ENTITY_OK && p->local_player->fields.living.Y == 18 &&
          error->slime_contact.entered && error->slime_contact.hurt_result &&
          error->slime_contact.sound_returned && mc_player_action_error_retire(error));
    CHECK(sc_lifecycle(f, p, input, &context));
    ok = true;
cleanup:
    p->local_player->fields.minecraft = prior_app;
    if (error != NULL)
        (void)mc_player_action_error_retire(error);
    if (slime != NULL)
        (void)mc_mob_tick_cleanup(slime, cleanup_error);
    if (registered) {
        bool removed = false;
        (void)mc_world_runtime_remove_world_access(world, access, &removed, NULL);
    }
    (void)mc_world_access_free(access, NULL);
    mc_entity_release(slime);
    (void)mc_math_classes_release(&math, NULL);
    (void)mc_client_stats_writer_retire(&writer, NULL);
    mc_player_session_retire(&session);
    mc_player_string_release(username);
    free(cleanup_error);
    free(error);
    free(app);
    return ok;
}
