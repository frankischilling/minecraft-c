/* Run after a direct comparison, with the Player in an already loaded Chunk. */
static bool bow_controller_controls(fixture *f, mc_math_classes *math) {
    mc_inventory_player *inventory = f->player->local_player->fields.player.c;
    mc_inventory_player_state slots;
    CHECK(mc_inventory_player_read_state(inventory, &slots) && slots.main_slots[0] != NULL);
    mc_item_stack *bow = slots.main_slots[0];
    mc_item_stack_fields original_bow;
    CHECK(mc_item_stack_fields_get(bow, &original_bow) == MC_ITEM_STACK_OK);
    CHECK(original_bow.id == 261 && original_bow.count == 1 &&
          mc_inventory_player_select_hotbar(inventory, 0, NULL) == MC_INVENTORY_OK);
    mc_item_stack *ammunition = NULL;
    CHECK(mc_item_stack_allocate(&ammunition) == MC_ITEM_STACK_OK &&
          mc_item_stack_construct(ammunition, 262, 2, 0) == MC_ITEM_STACK_OK &&
          mc_inventory_player_set(inventory, 29, ammunition, NULL) == MC_INVENTORY_OK);
    mc_client_singleplayer_controller *controller = NULL;
    CHECK(mc_client_singleplayer_controller_allocate(f->app.entities, f->app.profile, 0,
                                                     &controller,
                                                     NULL) == MC_SINGLEPLAYER_CONTROLLER_OK &&
          mc_client_singleplayer_controller_construct(controller, &f->app, NULL) ==
              MC_SINGLEPLAYER_CONTROLLER_OK);
    const mc_singleplayer_use_context sources = {.math = math};
    mc_java_random *item_random = NULL;
    CHECK(mc_registry_item_b_get(f->app.registry, &item_random, NULL) == MC_REGISTRY_OK &&
          item_random != NULL);
    for (int attempt = 0; attempt < 3; ++attempt) {
        f->world->fields.B = attempt == 0;
        mc_java_random expected = *item_random;
        if (attempt < 2)
            (void)mc_java_random_next_float(&expected);
        const size_t entities = f->world->fields.b->count;
        mc_singleplayer_use_call *call = NULL;
        const mc_singleplayer_use_status status =
            attempt == 2 ? mc_client_singleplayer_use_in_air_begin(controller, f->player, f->world,
                                                                   bow, &call, NULL)
                         : mc_client_singleplayer_use_in_air_with_sources_begin(
                               controller, f->player, f->world, bow, &sources, &call, NULL);
        CHECK(status == MC_SINGLEPLAYER_USE_OK);
        mc_singleplayer_use_state result;
        CHECK(mc_client_singleplayer_use_inspect(call, &result) && result.returned &&
              result.item_entered && result.item_returned && result.item != NULL &&
              result.same_stack && result.count_compared && !result.result &&
              !result.selected_slot_stored && !result.zero_slot_cleared &&
              result.count_before == 1 && result.count_after == 1 && result.source_pc == 79);
        CHECK(result.item->result_stack == bow && result.item->bow.consumed == (attempt < 2) &&
              result.item->bow.publication_returned == (attempt == 1) &&
              result.item->bow.publication_result == (attempt == 1) &&
              f->world->fields.b->count == entities + (attempt == 1 ? 1u : 0u) &&
              item_random->state == expected.state);
        if (attempt == 1) {
            mc_entity *arrow = result.item->bow.arrow;
            mc_arrow_state state;
            CHECK(arrow != NULL && f->world->fields.b->items[entities] == arrow &&
                  mc_arrow_inspect(arrow, &state) && state.phase == MC_ENTITY_READY &&
                  state.fields.c == f->player && state.fields.a && state.constructor_pc == 289);
        }
        mc_item_stack_fields current_bow, current_ammo;
        CHECK(mc_inventory_player_read_state(inventory, &slots) && slots.main_slots[0] == bow &&
              slots.main_slots[29] == (attempt == 0 ? ammunition : NULL) &&
              mc_item_stack_fields_get(bow, &current_bow) == MC_ITEM_STACK_OK &&
              current_bow.damage == original_bow.damage &&
              current_bow.count == original_bow.count &&
              mc_item_stack_fields_get(ammunition, &current_ammo) == MC_ITEM_STACK_OK &&
              current_ammo.count == (attempt == 0 ? 1 : 0));
        CHECK(mc_client_singleplayer_use_retire(&call, NULL) == MC_SINGLEPLAYER_USE_OK);
    }
    mc_item_stack_release(ammunition);
    CHECK(mc_client_singleplayer_controller_free(&controller, NULL) ==
          MC_SINGLEPLAYER_CONTROLLER_OK);
    return true;
}
