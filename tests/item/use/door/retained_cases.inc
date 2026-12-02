#include "../../../../src/entity/tick/execution_internal.h"
#include "../../../../src/world/runtime/mutation/world_execution_internal.h"
#include "../../../../src/world/runtime/world_tick_scheduled_internal.h"

typedef struct door_retained_fixture {
    mc_entity_tick_execution execution;
    mc_math_execution math;
    mc_world_runtime_execution_result result;
    mc_entity_tick_execution_world_token world;
    mc_world_mutation_execution_call *call;
    mc_world_mutation_error error;
    mc_world_storage_status raw;
} door_retained_fixture;

/* Enter through the ordinary notifying metadata setter. A real Button source
 * notifies the boundary Door; its first FD.s would otherwise acquire Chunk1.
 * The pure Block.f null receiver remains a separate actual Source failure. */
static bool door_retained_controls(door_fixture *d) {
    door_retained_fixture *s = calloc(1, sizeof(*s));
    CHECK(s != NULL);
    mc_world_runtime *world = d->f->world;
    static const mc_entity_tick_execution_site site = {"native.door", "run", "()V", 0};
    for (int mode = 0; mode < 2; ++mode) {
        CHECK(door_reset(d, 0, 1, 0));
        door_put(d, 14, 64, 8, 77, 0);
        door_put(d, 15, 64, 8, 64, 1);
        door_put(d, 15, 65, 8, 64, 9);
        const mc_world_access_source_callbacks callbacks = {.cell = door_cell_callback,
                                                            .range = door_range_callback};
        CHECK(mc_world_access_source_create(&callbacks, d, &d->access, NULL) ==
                  MC_WORLD_STORAGE_OK &&
              mc_world_runtime_add_world_access(world, d->access, NULL) == MC_WORLD_STORAGE_OK);
        mc_math_execution_init(&s->math, d->math);
        mc_entity_tick_execution_init(&s->execution, &s->math);
        mc_world_runtime_execution_result_init(&s->result);
        mc_world_mutation_error_init(&s->error);
        CHECK(mc_entity_tick_execution_push_world(&s->execution, world, site, &s->world) ==
              MC_WORLD_STORAGE_OK);
        const size_t calls = world->active_calls, leases = world->local_leases;
        const mc_world_mutation_execution_context context = {
            .execution = &s->execution,
            .code_classes = d->f->app.world_classes,
            .code = {{"lm", "e", "()V", 6}, {"lm", "e", "()V", 33}},
            .result = &s->result,
            .world = s->world};
        mc_block *const button = d->f->app.registry->blocks.m[77];
        CHECK(button != NULL);
        if (mode == 1)
            d->f->app.registry->blocks.m[77] = NULL;
        s->raw = MC_WORLD_STORAGE_LIMIT;
        const bool completed = mc_world_runtime_metadata_set_in_execution(
            &context, world, 14, 64, 8, 1, &s->call, &s->raw, &s->error);
        d->f->app.registry->blocks.m[77] = button;
        CHECK(!completed && s->call != NULL && world->active_calls == calls &&
              world->local_leases == leases && d->cells == 1 && d->ranges == 0 &&
              world->options.cache->count == 1 && mc_world_store_chunk_count(d->f->store) == 1 &&
              !s->result.selection_ready && !s->result.root_pending &&
              !s->error.power.weak_neighbors.entered && !s->error.power.weak_at.entered &&
              s->error.hook_class != NULL && strcmp(s->error.hook_class, "le") == 0 &&
              s->error.hook_method != NULL && strcmp(s->error.hook_method, "b(Lfd;IIII)V") == 0);
        int32_t cell[2];
        door_read_cell(d, 14, 64, 8, cell);
        CHECK(cell[0] == 77 && cell[1] == 1);
        door_read_cell(d, 15, 64, 8, cell);
        CHECK(cell[0] == 64 && cell[1] == 1);
        door_read_cell(d, 15, 65, 8, cell);
        CHECK(cell[0] == 64 && cell[1] == 9);
        mc_entity_tick_execution_site null_site = {"untouched", "run", "()V", -777};
        const bool source_null = mc_world_mutation_execution_source_null(s->call, &null_site);
        mc_world_scheduled_drain_error *scheduled = calloc(1, sizeof(*scheduled));
        CHECK(scheduled != NULL);
        scheduled->native_policy = true;
        scheduled->call.tick = s->error; /* Actual reached error, still held by s->call. */
        mc_world_scheduled_drain_classify_source(scheduled);
        if (mode == 0) {
            CHECK(s->raw == MC_WORLD_STORAGE_OK && !s->error.door_source_null &&
                  s->error.hook_bytecode == 214 &&
                  s->result.ownership_status == MC_WORLD_STORAGE_UNSUPPORTED_STATE &&
                  s->result.ownership_error.operation != NULL &&
                  strcmp(s->result.ownership_error.operation,
                         "Door indirect power requires retained descendants") == 0 &&
                  s->result.ownership_error.site.class_name != NULL &&
                  strcmp(s->result.ownership_error.site.class_name, "le") == 0 &&
                  s->result.ownership_error.site.pc == 214 && !source_null &&
                  null_site.pc == -777 && strcmp(null_site.class_name, "untouched") == 0 &&
                  scheduled->native_policy && scheduled->exception_class == NULL);
        } else {
            CHECK(s->raw == MC_WORLD_STORAGE_UNSUPPORTED_STATE && s->error.door_source_null &&
                  s->error.hook_bytecode == 203 &&
                  s->result.ownership_status == MC_WORLD_STORAGE_OK && source_null &&
                  null_site.class_name != NULL && strcmp(null_site.class_name, "le") == 0 &&
                  null_site.method != NULL && strcmp(null_site.method, "b") == 0 &&
                  null_site.descriptor != NULL &&
                  strcmp(null_site.descriptor, "(Lfd;IIII)V") == 0 && null_site.pc == 203 &&
                  !scheduled->native_policy && scheduled->exception_class != NULL &&
                  strcmp(scheduled->exception_class, "java/lang/NullPointerException") == 0);
        }
        free(scheduled); /* Its copied tick projection owns no separate occurrence. */
        CHECK(mc_world_mutation_execution_native_close(s->call) == MC_WORLD_STORAGE_OK &&
              mc_world_mutation_execution_retire(&s->call) == MC_WORLD_STORAGE_OK &&
              s->call == NULL &&
              mc_entity_tick_execution_pop_world(&s->execution, &s->world, true) ==
                  MC_WORLD_STORAGE_OK &&
              mc_entity_tick_execution_retire(&s->execution) == MC_WORLD_STORAGE_OK &&
              mc_math_execution_retire(&s->math) == MC_MATH_CLASS_OK && world->active_calls == 0 &&
              world->local_leases == 0 && door_remove_observer(d));
    }
    free(s);
    return true;
}
