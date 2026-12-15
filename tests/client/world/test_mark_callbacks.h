#include "client/world/source_chunk_renderer_internal.h"

/* These mark failures never enter a graphics, World, Registry or Entity child.
 * Compare declared leaves, without comparing structure padding. */
static bool mark_unreached_children(const mc_client_render_global_error *e) {
    return e->classes == 0 && e->graphics.status == 0 && e->cleanup_graphics.status == 0 &&
           e->cx.status == 0 && e->display.status == 0 && e->cleanup_display.status == 0 &&
           e->world.status == 0 && e->world.operation == NULL && e->world.system_error == 0 &&
           e->manager.status == 0 && e->model.status == 0 && e->bounds.status == 0 &&
           e->registry.status == 0 && e->registry.initializer_pc == 0 && e->sound.status == 0 &&
           e->entity.status == 0 && e->player.status == 0 && e->math.status == 0 &&
           e->image_download == NULL && e->image_buffer == NULL && e->tile_renderer == NULL &&
           e->render_distance == NULL && e->entity_culling == NULL && e->manager_draw == NULL &&
           e->tile_draw == NULL && e->particle == NULL && e->effects == NULL &&
           e->tile_identity_set == NULL && e->auxiliary_world == NULL;
}

/* A cold native N and one authored already-dirty section exercise marking
 * without a display or a completed graphics constructor. The source World and
 * its actual interface/receipt ownership are the existing GAME fixture's. */
static bool mark_callback_controls(mc_client_render_engine_classes *classes,
                                   mc_world_runtime *world) {
    bool ok = false;
    mc_client_render_global *owner = NULL;
    mc_client_render_global_error *detail = calloc(1, sizeof(*detail));
    mc_world_access_failure held = {0}, failure = {0};
    mc_world_storage_error cause = {0};
    const size_t count = world->fields.u->count, bindings = world->persistent_bindings;
    CHECK(detail != NULL &&
          mc_client_render_global_allocate(classes, NULL, &owner, detail) ==
              MC_CLIENT_RENDER_GLOBAL_OK &&
          mc_render_global_access_create(owner, &owner->access, detail) ==
              MC_CLIENT_RENDER_GLOBAL_OK &&
          mc_render_global_access_source_add(owner->access, world, detail) ==
              MC_CLIENT_RENDER_GLOBAL_OK);
    mc_world_access *identity = world->world_accesses.entries[count];
    mc_client_source_dk section = {.owner = owner, .fields.u = true};
    mc_client_source_dk *slot = &section;
    owner->fields.p = owner->fields.q = owner->fields.r = 1;
    owner->fields.o = &slot;
    owner->o_length = 1;
    CHECK(mc_world_access_call_cell(identity, world, 8, 8, 8, &cause, &failure) ==
              MC_WORLD_STORAGE_OK &&
          cause.status == MC_WORLD_STORAGE_OK && cause.operation == NULL &&
          failure.receiver == NULL && failure.receipt == NULL && failure.render_global == NULL);
    CHECK(mc_world_access_call_range(identity, world, 7, 7, 7, 9, 9, 9, &cause, &failure) ==
              MC_WORLD_STORAGE_OK &&
          cause.status == MC_WORLD_STORAGE_OK && failure.receipt == NULL && section.fields.u);
    /* Reach one known slot with negative coordinates on all three axes. */
    mc_client_source_dk *grid[60] = {0};
    grid[35] = &section;
    owner->fields.p = 3;
    owner->fields.q = 4;
    owner->fields.r = 5;
    owner->fields.o = grid;
    owner->o_length = COUNT(grid);
    CHECK(mc_render_global_mark_cell(owner, -8, -8, -40, detail) == MC_CLIENT_RENDER_GLOBAL_OK &&
          detail->source_returned && section.fields.u);
    owner->fields.p = -3;
    CHECK(mc_render_global_mark_cell(owner, -8, 8, 8, detail) ==
              MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY &&
          detail->source_pc == 179 && detail->parent.pc == 19 && !detail->source_returned);

    owner->fields.p = 0;
    CHECK(mc_render_global_mark_cell(owner, 8, 8, 8, detail) ==
              MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY &&
          detail->source_pc == 68 && detail->parent.pc == 19);
    owner->fields.p = 3;
    owner->fields.q = 0;
    CHECK(mc_render_global_mark_cell(owner, 8, 8, 8, detail) ==
              MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY &&
          detail->source_pc == 102 && detail->parent.pc == 19);
    owner->fields.q = 4;
    owner->fields.r = 0;
    CHECK(mc_render_global_mark_cell(owner, 8, 8, 8, detail) ==
              MC_CLIENT_RENDER_GLOBAL_UNIMPLEMENTED_DEPENDENCY &&
          detail->source_pc == 137 && detail->parent.pc == 19);

    /* One-block expansion wraps at both extremes and leaves an empty X span.
     * It never reaches the zero-width remainder or the grid. */
    owner->fields.p = 0;
    owner->fields.o = NULL;
    CHECK(mc_render_global_mark_cell(owner, INT32_MIN, 8, 8, detail) ==
              MC_CLIENT_RENDER_GLOBAL_OK &&
          detail->source_returned);
    CHECK(mc_render_global_mark_cell(owner, INT32_MAX, 8, 8, detail) ==
              MC_CLIENT_RENDER_GLOBAL_OK &&
          detail->source_returned);
    owner->fields.p = owner->fields.q = owner->fields.r = 1;
    owner->fields.o = &slot;
    owner->o_length = 1;
    section.fields.u = false;
    CHECK(mc_world_access_call_cell(identity, world, 8, 8, 8, &cause, &failure) ==
              MC_WORLD_STORAGE_UNSUPPORTED_STATE &&
          failure.receipt != NULL && failure.render_global != NULL &&
          failure.render_global->status == MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE &&
          failure.render_global->source_pc == 196 && failure.render_global->parent.pc == 19 &&
          mark_unreached_children(failure.render_global) && !section.fields.u);
    void *members[1] = {NULL};
    mc_client_render_list dirty = {.entries = members, .capacity = 1};
    owner->fields.m = &dirty;
    CHECK(mc_world_access_call_range(identity, world, 7, 7, 7, 9, 9, 9, &cause, &failure) ==
              MC_WORLD_STORAGE_OK &&
          failure.receipt == NULL && section.fields.u && dirty.count == 1 && dirty.mod_count == 1 &&
          dirty.entries[0] == &section);
    const size_t limit = owner->arena.options.max_constructor_bytes;
    owner->arena.options.max_constructor_bytes = 0;
    mc_world_storage_status status =
        mc_world_access_call_cell(identity, world, 8, 8, 8, &cause, &failure);
    owner->arena.options.max_constructor_bytes = limit;
    CHECK(status == MC_WORLD_STORAGE_LIMIT && failure.receipt == NULL &&
          strcmp(cause.operation, "RenderGlobal callback native frame limit") == 0);
    const size_t receipt_holds = identity->receipt_holds;
    identity->receipt_holds = SIZE_MAX;
    status = mc_world_access_call_range(identity, world, 7, 7, 7, 9, 9, 9, &cause, &failure);
    identity->receipt_holds = receipt_holds;
    CHECK(status == MC_WORLD_STORAGE_LIMIT && failure.receipt == NULL &&
          strcmp(cause.operation, "WorldAccess receipt owner limit") == 0);
    owner->fields.o = NULL;
    CHECK(mc_world_access_call_cell(identity, world, 8, 8, 8, &cause, &failure) ==
              MC_WORLD_STORAGE_UNSUPPORTED_STATE &&
          failure.receipt != NULL && failure.render_global != NULL &&
          failure.render_global->status == MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE &&
          failure.render_global->source_pc == 179 && failure.render_global->parent.pc == 19 &&
          !failure.render_global->source_returned &&
          mark_unreached_children(failure.render_global));
    const mc_world_access_failure original = failure;
    CHECK(mc_world_access_failure_retain(&original, &held) == MC_WORLD_STORAGE_OK);
    CHECK(mc_world_access_call_range(identity, world, 7, 7, 7, 9, 9, 9, &cause, &failure) ==
              MC_WORLD_STORAGE_UNSUPPORTED_STATE &&
          failure.receipt != original.receipt && failure.render_global != original.render_global &&
          failure.render_global->source_pc == 179 && failure.render_global->parent.pc == 19 &&
          mark_unreached_children(failure.render_global));
    CHECK(mc_render_global_access_detach_all(owner->access, detail) ==
              MC_CLIENT_RENDER_GLOBAL_BUSY &&
          world->fields.u->count == count + 1u && original.render_global->source_pc == 179);
    const char *exception = NULL;
    CHECK(mc_world_access_failure_source_exception(&held, &exception) &&
          strcmp(exception, "java/lang/NullPointerException") == 0);
    mc_world_access_failure_release(&held);
    CHECK(mc_render_global_access_detach_all(owner->access, detail) == MC_CLIENT_RENDER_GLOBAL_OK &&
          world->fields.u->count == count && world->persistent_bindings == bindings);
    CHECK(mc_world_access_call_cell(identity, world, 8, 8, 8, &cause, &failure) ==
              MC_WORLD_STORAGE_BUSY &&
          failure.render_global != NULL && failure.render_global->native_policy &&
          failure.render_global->source_pc == 0 && !failure.render_global->source_returned &&
          mark_unreached_children(failure.render_global));
    CHECK(original.render_global->source_pc == 179 &&
          mark_unreached_children(original.render_global));
    mc_render_global_access_state state;
    CHECK(mc_render_global_access_inspect(owner->access, &state) && state.active_callbacks == 0 &&
          state.retained_failures == 4 && state.registrations == 0);
    ok = true;
cleanup:
    mc_world_access_failure_release(&held);
    if (owner != NULL) {
        owner->fields.m = NULL;
        owner->fields.o = NULL;
        owner->o_length = 0;
        owner->fields.p = owner->fields.q = owner->fields.r = 0;
        if (owner->access != NULL &&
            mc_render_global_access_retire(&owner->access, detail) != MC_CLIENT_RENDER_GLOBAL_OK)
            ok = false;
        if (mc_client_render_global_release(&owner, detail) != MC_CLIENT_RENDER_GLOBAL_OK)
            ok = false;
    }
    free(detail);
    return ok;
}
