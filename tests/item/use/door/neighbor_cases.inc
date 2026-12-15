/* Exercise LE neighbor changes after HU's independent placement rows have returned. */
#include "../../../../src/world/runtime/mutation/mutation_internal.h"

static bool door_neighbor_call(door_fixture *d, const mc_block *block, int32_t y, int32_t source_id,
                               mc_world_mutation_error *error) {
    mc_world_runtime *world = d->f->world;
    mc_world_mutation_error_init(error);
    if (mc_world_runtime_call_enter(world, NULL) != MC_WORLD_STORAGE_OK)
        return false;
    const bool result = mc_world_mutation_block_neighbor(world, block, 8, y, 8, source_id, error);
    mc_world_runtime_call_leave(world);
    return result;
}

static bool door_neighbor_controls(door_fixture *d) {
    fixture *f = d->f;
    mc_world_runtime *world = f->world;
    const mc_block *wood = NULL, *iron = NULL;
    CHECK(mc_registry_block_static_get(f->app.registry, "aF", &wood, NULL) == MC_REGISTRY_OK &&
          mc_registry_block_static_get(f->app.registry, "aM", &iron, NULL) == MC_REGISTRY_OK &&
          wood != NULL && iron != NULL);
    mc_world_mutation_error *error = malloc(sizeof(*error));
    CHECK(error != NULL);
    const bool remote = world->fields.B;
    world->fields.B = false;
    /* Surround the pair with air. The support and the notification source are
     * supplied independently, exactly as they are to LE.b in the game. */
    for (int32_t x = 7; x <= 9; ++x)
        for (int32_t z = 7; z <= 9; ++z)
            for (int32_t y = 62; y <= 67; ++y)
                door_put(d, x, y, z, 0, 0);
    door_put(d, 8, 63, 8, 1, 0);
    const size_t entities = world->fields.b->count;
    const mc_block *blocks[] = {wood, iron};
    for (size_t i = 0; i < 2; ++i) {
        const int32_t id = blocks[i]->fields.bn;
        door_put(d, 8, 64, 8, id, 1);
        door_put(d, 8, 65, 8, id, 9);
        CHECK(door_neighbor_call(d, blocks[i], 64, id, error));
        CHECK(door_neighbor_call(d, blocks[i], 65, id, error));
        CHECK(door_cell_is(d, 64, id, 1) && door_cell_is(d, 65, id, 9));
        /* ID 77 can provide power. No button exists beside the Door in this
         * prepared World, so both ordinary power reads return false. */
        door_put(d, 8, 64, 8, id, 5);
        door_put(d, 8, 65, 8, id, 13);
        CHECK(door_neighbor_call(d, blocks[i], 65, 77, error));
        CHECK(door_cell_is(d, 64, id, 1) && door_cell_is(d, 65, id, 9));
        CHECK(!door_neighbor_call(d, blocks[i], 64, 250, error) && error->door_source_null &&
              error->hook_bytecode == 203);
        CHECK(!door_neighbor_call(d, blocks[i], 65, 1024, error) && error->hook_bytecode == 55);
        door_put(d, 8, 64, 8, 0, 0);
        CHECK(door_neighbor_call(d, blocks[i], 65, 0, error) && door_cell_is(d, 65, 0, 0));
        CHECK(world->fields.b->count == entities);
    }
    /* An orphan lower half drops only in the local World. Support loss
     * removes both halves before the original lower-half drop is published. */
    world->fields.B = true;
    door_put(d, 8, 64, 8, 71, 2);
    CHECK(door_neighbor_call(d, iron, 64, 0, error) && door_cell_is(d, 64, 0, 0) &&
          world->fields.b->count == entities);
    world->fields.B = false;
    door_put(d, 8, 63, 8, 0, 0);
    door_put(d, 8, 64, 8, 64, 2);
    door_put(d, 8, 65, 8, 64, 10);
    CHECK(door_neighbor_call(d, wood, 64, 0, error) && door_cell_is(d, 64, 0, 0) &&
          door_cell_is(d, 65, 0, 0) && world->fields.b->count == entities + 1);
    mc_item_stack *stack = NULL;
    mc_item_stack_fields fields;
    CHECK(mc_item_entity_stack_get(world->fields.b->items[entities], &stack) == MC_ENTITY_OK &&
          mc_item_stack_fields_get(stack, &fields) == MC_ITEM_STACK_OK && fields.id == 324 &&
          fields.count == 1 && fields.damage == 0);
    mc_item_stack_release(stack);
    world->fields.B = remote;
    free(error);
    return true;
}
