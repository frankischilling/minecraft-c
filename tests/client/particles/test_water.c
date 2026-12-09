#define main mc_water_particle_statistics_fixture_main
#include "../statistics/test_player_dispatch.c"
#undef main

#include "client/particles/effect_renderer_internal.h"
#include "client/particles/render_internal.h"
#include "client/render_engine/internal.h"
#include "client/render_engine/nw.h"
#include "client/startup/application_owner.h"
#include "client/world/render_global_access.h"
#include "client/world/render_global_internal.h"
#include "core/java/random_profile_internal.h"
#include "entity/construction_internal.h"
#include "entity/particles/particle_internal.h"
#include "mc/client/sound/backend.h"
#include "mc/entity/tick/environment.h"
#include "mc/world/runtime/presentation.h"
#include "world/runtime/runtime_internal.h"
#include "world/storage/generated_internal.h"

#include <inttypes.h>

static uint64_t bits(double value) {
    uint64_t raw;
    memcpy(&raw, &value, sizeof(raw));
    return raw;
}

static size_t block_index(unsigned int x, unsigned int y, unsigned int z) {
    return (x << 11) | (z << 7) | y;
}

static bool publish_chunk(fixture *f, int32_t x, int32_t z, mc_chunk_state **out) {
    uint8_t *blocks = calloc(MC_CHUNK_BLOCKS, 1);
    mc_world_chunk *chunk = NULL;
    CHECK(blocks != NULL &&
          mc_world_store_create_generated(f->store, f->world, 0, x, z, &blocks, MC_CHUNK_BLOCKS,
                                          &chunk, NULL) == MC_WORLD_STORAGE_OK &&
          blocks == NULL);
    *out = mc_world_chunk_state(chunk);
    CHECK(*out != NULL &&
          mc_chunk_cache_publish(mc_world_runtime_acquisition(f->world)->cache, x, z, *out));
    return true;
}

static bool comparison(fixture *f, mc_chunk_state *chunk, mc_math_classes *math,
                       mc_item_particle_tick_error *error) {
    static const struct {
        bool bubble;
        uint8_t id, metadata;
        int32_t lifetime;
        double y;
    } cases[] = {
        {true, 9, 0, 1, 64.5},   {true, 8, 3, 0, 64.5},  {true, 9, 0, INT32_MIN, 64.5},
        {true, 0, 0, 4, 64.5},   {true, 11, 0, 4, 64.5}, {true, 1, 0, 4, 64.5},
        {false, 0, 0, 4, 64.5},  {false, 0, 0, 0, 64.5}, {false, 9, 0, 4, 64.5},
        {false, 9, 7, 4, 64.5},  {false, 9, 8, 4, 64.5}, {false, 9, 1, 4, 64.75},
        {false, 11, 0, 4, 64.5}, {false, 1, 0, 4, 64.5}, {false, 0, 0, 0, 64.5},
    };

    const size_t cell = block_index(15, 64, 15);
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const bool bubble = cases[i].bubble;
        chunk->data->blocks[cell] = cases[i].id;
        chunk->data->metadata[cell / 2u] = cases[i].metadata;
        mc_entity *p = NULL;
        const mc_entity_class_kind kind =
            bubble ? MC_ENTITY_CLASS_KIND_BUBBLE_PARTICLE : MC_ENTITY_CLASS_KIND_SPLASH_PARTICLE;
        CHECK(mc_entity_allocate_canonical(f->app.entities, kind, "Water particle fixture", &p,
                                           NULL) == MC_ENTITY_OK);
        const mc_entity_status constructed =
            mc_water_particle_construct_entered(p, kind, f->world, math, -.5, cases[i].y, -.5, .125,
                                                -0.0, -.25, NULL, &error->particle);
        const mc_particle_constructor_random *random = &error->particle.constructor_random;
        const mc_entity_base_fields initial = p->base;
        mc_particle_fields *fields = &p->particle->fields;
        mc_java_random replay = random->own_initial;
        for (size_t draw = 0; draw < random->own_count; ++draw)
            CHECK(mc_java_random_next_float(&replay) == random->own_values[draw]);
        int32_t texture = 0;
        if (!bubble)
            CHECK(mc_java_random_next_bounded(&replay, 4, &texture));
        CHECK(constructed == MC_ENTITY_OK && mc_particle_constructor_returned(p) &&
              random->math_count == (bubble ? 9u : 7u) && random->own_count == (bubble ? 5u : 4u) &&
              replay.state == p->random->state && initial.width == (bubble ? .02f : .01f) &&
              initial.height == initial.width && fields->b == (bubble ? 32 : 20 + texture) &&
              fields->i == 1.0f && fields->j == 1.0f && fields->k == 1.0f);
        if (!bubble)
            CHECK(initial.velocity_x == .125 && initial.velocity_y == .1 &&
                  initial.velocity_z == -.25 && fields->h == .04f);
        p->base.bq = true;
        const bool grounded = i == 14;
        p->base.aX = grounded;
        p->base.velocity_x = .125;
        p->base.velocity_y = .0625;
        p->base.velocity_z = -.125;
        fields->e = 17;
        fields->f = cases[i].lifetime;
        mc_java_math_random_owner *math_random = f->app.profile->math;
        mc_java_random expected_math = {.state = atomic_load(&math_random->state)};
        if (grounded)
            (void)mc_java_random_next_double(&expected_math);
        const mc_entity_status ticked = mc_water_particle_tick(p, f->app.registry, NULL, error);
        const mc_entity_base_fields after = p->base;
        const mc_particle_fields final_fields = *fields;
        CHECK(atomic_load(&math_random->state) == expected_math.state);
        if (i == 0) {
            CHECK(mc_entity_set_world(p, NULL, NULL) == MC_ENTITY_OK);
            fields->f = 8;
            CHECK(mc_water_particle_tick(p, f->app.registry, NULL, error) ==
                      MC_ENTITY_STATE_ERROR &&
                  error->particle.tick_pc == 113 && error->particle.source_exception &&
                  !error->particle.native_policy && fields->f == 8 && p->base.aK == after.y &&
                  p->base.y > after.y && !p->base.be);
        }
        mc_entity_release(p);
        CHECK(ticked == MC_ENTITY_OK && after.aJ == -.5 && after.aK == cases[i].y &&
              after.aL == -.5);
        printf("WATER %zu %d %" PRId32 " %" PRId32 " %016" PRIx64 " %016" PRIx64 " %016" PRIx64
               " %016" PRIx64 " %016" PRIx64 " %016" PRIx64 "\n",
               i, after.be ? 1 : 0, final_fields.e, final_fields.f, bits(after.x), bits(after.y),
               bits(after.z), bits(after.velocity_x), bits(after.velocity_y),
               bits(after.velocity_z));
    }
    return true;
}

static bool sprite_draw(fixture *f, mc_math_classes *math, mc_client_effect_renderer *target,
                        mc_entity *bubble, mc_entity *splash,
                        mc_client_render_engine_classes *graphics) {
    mc_effect_draw_error *error = calloc(1, sizeof(*error));
    mc_client_graphics_error *graphics_error = calloc(1, sizeof(*graphics_error));
    mc_client_effect_draw_call *call = NULL;
    mc_client_tessellator *nw = NULL;
    CHECK(error != NULL && graphics_error != NULL &&
          mc_client_nw_active_use(graphics, (mc_client_graphics_site){"dn", "a", "(Lsn;F)V", 228},
                                  &nw, graphics_error) &&
          mc_client_nw_begin_quads(nw, graphics_error));
    const mc_effect_draw_services services = {.math = math, .graphics = graphics};
    CHECK(mc_client_effect_renderer_sprites_begin(target, f->player, .5f, &services, &call,
                                                  error) == MC_EFFECT_DRAW_OK &&
          call != NULL && call->state.empty);
    call->nw = nw;
    call->state.cos_yaw = call->state.cos_pitch = 1.0f;
    mc_entity *particles[] = {bubble, splash};
    for (size_t i = 0; i < 2; ++i) {
        CHECK(mc_entity_retain(particles[i]) == MC_ENTITY_OK);
        call->current = particles[i];
        call->state.current = particles[i];
        CHECK(mc_effect_draw_particle(call, 291) && call->state.item_particle_returned &&
              call->state.item_vertices_returned == 4);
        const int32_t texture = particles[i]->particle->fields.b;
        CHECK(call->state.item_u0 == (float)(texture % 16) / 16.0f &&
              call->state.item_v0 == (float)(texture / 16) / 16.0f &&
              call->state.item_half_size == .1f * particles[i]->particle->fields.g);
        if (i == 0) {
            mc_entity_release(call->current);
            call->current = NULL;
            call->state.current = NULL;
        }
    }
    mc_client_nw_fields written;
    CHECK(mc_client_nw_fields_get(nw, &written) && written.o == 96 && written.h == 12 &&
          written.p == 8);
    CHECK(mc_client_effect_renderer_draw_retire(&call, error) == MC_EFFECT_DRAW_OK);
    free(graphics_error);
    free(error);
    return true;
}

static bool water_entry(fixture *f, mc_chunk_state *chunk, mc_math_classes *math) {
    mc_sound_backend *backend = NULL;
    mc_sound_manager_shared *sound = NULL;
    mc_client_render_engine_classes *graphics = NULL;
    mc_client_render_global *owner = NULL;
    mc_client_effect_renderer *effects = NULL, *empty = NULL;
    mc_client_render_global_error *global_error = calloc(1, sizeof(*global_error));
    mc_effect_renderer_error *effect_error = calloc(1, sizeof(*effect_error));
    mc_entity_tick_error *tick_error = calloc(1, sizeof(*tick_error));
    CHECK(global_error != NULL && effect_error != NULL && tick_error != NULL);
    for (unsigned int x = 7; x <= 10; ++x)
        for (unsigned int z = 7; z <= 10; ++z)
            for (unsigned int y = 7; y <= 10; ++y)
                chunk->data->blocks[block_index(x, y, z)] = 9;

    CHECK(mc_client_application_lifetime_register(&f->app, NULL) == MC_CLIENT_APPLICATION_OWNER_OK);
    mc_sound_manager_backend calls;
    CHECK(mc_sound_backend_create(f->app.profile, NULL, &backend, NULL) == MC_SOUND_BACKEND_OK &&
          mc_sound_backend_manager_interface(backend, &calls) &&
          mc_sound_manager_shared_create(&calls, &sound, NULL) == MC_SOUND_OK &&
          mc_sound_manager_create(sound, f->app.profile, MC_SOUND_POOL_MAX_ALLOCATION_BYTES,
                                  &f->app.B, NULL) == MC_SOUND_OK);
    CHECK(mc_client_render_engine_classes_allocate_context(NULL, NULL, NULL, &graphics) ==
          MC_CLIENT_RENDER_ENGINE_OK);
    CHECK(mc_client_effect_renderer_allocate(f->app.entities, NULL, &effects, NULL) ==
          MC_EFFECT_RENDERER_OK);
    CHECK(mc_client_effect_renderer_construct(effects, f->world, NULL, NULL) ==
          MC_EFFECT_RENDERER_OK);
    CHECK(mc_client_effect_renderer_allocate(f->app.entities, NULL, &empty, NULL) ==
          MC_EFFECT_RENDERER_OK);
    CHECK(mc_client_effect_renderer_construct(empty, f->world, NULL, NULL) ==
          MC_EFFECT_RENDERER_OK);
    CHECK(mc_client_render_global_allocate(graphics, NULL, &owner, global_error) ==
          MC_CLIENT_RENDER_GLOBAL_OK);
    const size_t bindings = f->world->persistent_bindings;
    f->app.i = f->player;
    f->app.effect_renderer = effects;
    f->app.source_math_classes = math;
    owner->fields.t = &f->app;
    owner->fields.k = f->world;
    CHECK(mc_render_global_access_create(owner, &owner->access, global_error) ==
              MC_CLIENT_RENDER_GLOBAL_OK &&
          mc_render_global_access_source_add(owner->access, f->world, global_error) ==
              MC_CLIENT_RENDER_GLOBAL_OK);

    mc_entity *p = f->player;
    p->base.offset = p->base.y_size = 0.0f;
    p->base.bx = p->base.private_c = false;
    CHECK(mc_entity_set_position(p, 8.5, 8.0, 8.5) == MC_ENTITY_OK);
    CHECK(mc_entity_set_velocity(p, 0, .125) == MC_ENTITY_OK &&
          mc_entity_set_velocity(p, 1, -.25) == MC_ENTITY_OK);
    const mc_entity_status ticked =
        mc_entity_tick_base_body_with_math(p, f->app.registry, math, NULL, tick_error);
    if (ticked != MC_ENTITY_OK)
        fprintf(stderr, "Water entry at %u: %s\n", tick_error->base_bytecode,
                tick_error->operation == NULL ? "(no operation)" : tick_error->operation);
    CHECK(ticked == MC_ENTITY_OK && p->base.bx);
    mc_effect_renderer_snapshot queued;
    CHECK(mc_client_effect_renderer_read(effects, &queued) && queued.sizes[0] == 26 &&
          queued.sizes[1] == 0 && queued.sizes[2] == 0 && queued.sizes[3] == 0);
    for (size_t i = 0; i < 26; ++i) {
        mc_entity *particle = effects->layers[0]->elements[i];
        CHECK(mc_entity_is_kind(particle, i < 13 ? MC_ENTITY_CLASS_KIND_BUBBLE_PARTICLE
                                                 : MC_ENTITY_CLASS_KIND_SPLASH_PARTICLE) &&
              particle->base.world == f->world && !particle->base.bq);
    }
    CHECK(sprite_draw(f, math, empty, effects->layers[0]->elements[0],
                      effects->layers[0]->elements[13], graphics));
    CHECK(mc_entity_tick_base_body_with_math(p, f->app.registry, math, NULL, tick_error) ==
              MC_ENTITY_OK &&
          mc_client_effect_renderer_read(effects, &queued) && queued.sizes[0] == 26);
    const mc_effect_renderer_status effect_ticked =
        mc_client_effect_renderer_tick_in_context(effects, f->app.registry, NULL, effect_error);
    if (effect_ticked != MC_EFFECT_RENDERER_OK)
        fprintf(stderr, "Water effect tick at %u: %s\n", effect_error->particle.tick_pc,
                effect_error->particle.operation == NULL ? "(no operation)"
                                                         : effect_error->particle.operation);
    CHECK(effect_ticked == MC_EFFECT_RENDERER_OK);
    CHECK(mc_client_effect_renderer_read(effects, &queued) && !queued.tick_pending);
    for (size_t i = 0; i < queued.sizes[0]; ++i)
        effects->layers[0]->elements[i]->particle->fields.f = 0;
    CHECK(mc_client_effect_renderer_tick_in_context(effects, f->app.registry, NULL, effect_error) ==
              MC_EFFECT_RENDERER_OK &&
          mc_client_effect_renderer_read(effects, &queued) && queued.sizes[0] == 0);

    CHECK(mc_client_render_global_retire(&owner, global_error) == MC_CLIENT_RENDER_GLOBAL_OK &&
          f->world->persistent_bindings == bindings);
    f->app.i = NULL;
    f->app.effect_renderer = NULL;
    f->app.source_math_classes = NULL;
    CHECK(mc_client_effect_renderer_free(&empty) == MC_EFFECT_RENDERER_OK &&
          mc_client_effect_renderer_free(&effects) == MC_EFFECT_RENDERER_OK &&
          mc_client_render_engine_classes_release(graphics) == MC_CLIENT_RENDER_ENGINE_OK &&
          mc_sound_manager_retire(&f->app.B, NULL) == MC_SOUND_OK &&
          mc_sound_manager_shared_retire(&sound, NULL) == MC_SOUND_OK &&
          mc_sound_backend_retire(&backend, NULL) == MC_SOUND_BACKEND_OK &&
          mc_client_application_lifetime_retire(&f->app, NULL) == MC_CLIENT_APPLICATION_OWNER_OK);
    free(tick_error);
    free(effect_error);
    free(global_error);
    return true;
}

int main(int argc, char **argv) {
    if (argc != 3 || !mc_math_trig_init(&trig))
        return 2;
    fixture *f = calloc(1, sizeof(*f));
    mc_item_particle_tick_error *error = calloc(1, sizeof(*error));
    mc_math_classes *math = NULL;
    if (f == NULL || error == NULL ||
        mc_math_classes_create(SIZE_MAX, &math, NULL) != MC_MATH_CLASS_OK ||
        !setup(f, argv[1], argv[2], true))
        return 1;
    mc_chunk_state *negative = NULL, *positive = NULL;
    mc_chunk_cache *cache = mc_world_runtime_acquisition(f->world)->cache;
    if (!publish_chunk(f, -1, -1, &negative) || !publish_chunk(f, 0, 0, &positive) ||
        !comparison(f, negative, math, error) || !water_entry(f, positive, math) ||
        mc_math_classes_release(&math, NULL) != MC_MATH_CLASS_OK ||
        mc_world_runtime_retire_entity_containers(f->world, NULL) != MC_WORLD_STORAGE_OK ||
        !mc_chunk_cache_init(cache, cache->entries, cache->capacity, cache->insertions,
                             cache->insertion_capacity) ||
        mc_world_store_retire_chunk(f->store, negative, NULL) != MC_WORLD_STORAGE_OK ||
        mc_world_store_retire_chunk(f->store, positive, NULL) != MC_WORLD_STORAGE_OK ||
        !teardown(f))
        return 1;
    free(error);
    free(f);
    printf("PASS: %zu water particle checks\n", checks);
    return 0;
}
