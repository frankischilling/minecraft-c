#include "mc/world/runtime/auxiliary.h"

typedef struct activation_observer {
    mc_entity *player;
    int32_t cell_y[24], range_y[2], effect_y;
    size_t cells, ranges, effects;
    bool refuse_effect;
} activation_observer;

static mc_world_storage_status activation_cell(void *ctx, mc_world_runtime *world, int32_t x,
                                               int32_t y, int32_t z, mc_world_storage_error *err) {
    (void)world;
    (void)err;
    activation_observer *o = ctx;
    if (x != 8 || z != 8 || o->cells >= sizeof(o->cell_y) / sizeof(o->cell_y[0]))
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    o->cell_y[o->cells++] = y;
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status activation_range(void *ctx, mc_world_runtime *world, int32_t x1,
                                                int32_t y1, int32_t z1, int32_t x2, int32_t y2,
                                                int32_t z2, mc_world_storage_error *err) {
    (void)world;
    (void)err;
    activation_observer *o = ctx;
    if (x1 != 8 || x2 != 8 || z1 != 8 || z2 != 8)
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    o->range_y[0] = y1;
    o->range_y[1] = y2;
    ++o->ranges;
    return MC_WORLD_STORAGE_OK;
}

static mc_world_storage_status activation_effect(void *ctx, mc_world_runtime *world,
                                                 mc_entity *player, int32_t effect, int32_t x,
                                                 int32_t y, int32_t z, int32_t data,
                                                 mc_world_storage_error *err) {
    (void)world;
    activation_observer *o = ctx;
    if (x != 8 || z != 8 || effect != 1003 || data != 0)
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    ++o->effects;
    o->effect_y = y;
    o->player = player;
    if (o->refuse_effect) {
        *err = (mc_world_storage_error){MC_WORLD_STORAGE_BUSY, "Door effect refused", 0};
        return MC_WORLD_STORAGE_BUSY;
    }
    return MC_WORLD_STORAGE_OK;
}

static bool door_activation_controls(door_fixture *d) {
    fixture *f = d->f;
    mc_world_runtime *world = f->world;
    const mc_block *wood = NULL, *iron = NULL;
    CHECK(mc_registry_block_static_get(f->app.registry, "aF", &wood, NULL) == MC_REGISTRY_OK &&
          mc_registry_block_static_get(f->app.registry, "aM", &iron, NULL) == MC_REGISTRY_OK);
    mc_world_placement_error *e = calloc(1, sizeof(*e));
    CHECK(e != NULL);
    bool out = false;
    CHECK(mc_world_block_activate(f->app.registry, iron, NULL, 8, 64, 8, NULL, &out, e) ==
              MC_WORLD_STORAGE_OK &&
          out && e->site.pc == 11 && e->query_count == 0 && mc_world_placement_error_retire(e));
    CHECK(mc_world_block_activate(f->app.registry, wood, NULL, 8, 64, 8, NULL, &out, e) !=
              MC_WORLD_STORAGE_OK &&
          out && e->source_exception && e->site.pc == 17 && mc_world_placement_error_retire(e));
    activation_observer o = {0};
    const mc_world_access_callbacks callbacks = {
        .cell = activation_cell, .range = activation_range, .auxiliary = activation_effect};
    mc_world_access *access = NULL;
    CHECK(mc_world_access_create(&callbacks, &o, &access, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(world, access, NULL) == MC_WORLD_STORAGE_OK);
    door_put(d, 8, 63, 8, 1, 0);
    door_put(d, 8, 64, 8, 64, 1);
    door_put(d, 8, 65, 8, 64, 9);
    out = false;
    CHECK(mc_world_block_activate(f->app.registry, wood, world, 8, 65, 8, f->player, &out, e) ==
              MC_WORLD_STORAGE_OK &&
          out && e->site.pc == 62 && door_cell_is(d, 64, 64, 5) && door_cell_is(d, 65, 64, 13) &&
          o.effects == 1 && o.effect_y == 64 && o.player == f->player && o.ranges >= 1 &&
          o.range_y[0] == 63 && o.range_y[1] == 64 && e->door_effect != NULL &&
          e->door_effect->returned && mc_world_placement_error_retire(e));
    CHECK(mc_world_block_clicked(f->app.registry, wood, world, 8, 64, 8, NULL, e) ==
              MC_WORLD_STORAGE_OK &&
          e->site.pc == 12 && e->caller.pc == 8 && door_cell_is(d, 64, 64, 1) &&
          door_cell_is(d, 65, 64, 9) && o.effects == 2 && o.player == NULL &&
          mc_world_placement_error_retire(e));
    o.refuse_effect = true;
    out = false;
    CHECK(mc_world_block_activate(f->app.registry, wood, world, 8, 64, 8, NULL, &out, e) ==
              MC_WORLD_STORAGE_BUSY &&
          !out && e->site.pc == 134 && e->native_policy && door_cell_is(d, 64, 64, 5) &&
          door_cell_is(d, 65, 64, 13) && o.effects == 3 && mc_world_placement_error_retire(e));
    o.refuse_effect = false;
    door_put(d, 8, 64, 8, 0, 0);
    CHECK(mc_world_block_activate(f->app.registry, wood, world, 8, 65, 8, NULL, &out, e) ==
              MC_WORLD_STORAGE_OK &&
          out && e->site.pc == 62 && o.effects == 3 && mc_world_placement_error_retire(e));
    /* The unmodified upper-half method recurses through any matching Door ID. */
    door_put(d, 8, 64, 8, 64, 1);
    for (int32_t y = 65; y <= 72; ++y)
        door_put(d, 8, y, 8, 64, 9);
    CHECK(mc_world_block_activate(f->app.registry, wood, world, 8, 72, 8, NULL, &out, e) ==
              MC_WORLD_STORAGE_OK &&
          out && e->site.pc == 62 && o.effects == 4 && o.effect_y == 64 &&
          door_cell_is(d, 64, 64, 5) && door_cell_is(d, 65, 64, 13) &&
          mc_world_placement_error_retire(e));
    for (int32_t y = 66; y <= 72; ++y)
        door_put(d, 8, y, 8, 0, 0);
    bool removed;
    CHECK(mc_world_runtime_remove_world_access(world, access, &removed, NULL) ==
              MC_WORLD_STORAGE_OK &&
          removed && mc_world_access_free(access, NULL) == MC_WORLD_STORAGE_OK);
    free(e);
    return true;
}
