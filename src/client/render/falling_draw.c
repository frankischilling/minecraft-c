#include "falling_draw_internal.h"

#include "block/registry/runtime_internal.h"
#include "blocks/internal.h"
#include "living_draw/internal.h"

static const char falling_descriptor[] = "(Lju;DDDFF)V";
static const uint16_t terrain_units[] = {'/', 't', 'e', 'r', 'r', 'a',
                                         'i', 'n', '.', 'p', 'n', 'g'};
static const mc_player_string terrain = {SIZE_MAX, sizeof terrain_units / sizeof *terrain_units,
                                         terrain_units};

static void falling_at(ld_frame *f, int32_t pc) {
    ld_at(f, "gn", "a", falling_descriptor, pc);
}

static bool falling_floor(ld_frame *f, double value, int32_t pc, int32_t *out) {
    falling_at(f, pc);
    if (!ld_capture(f, mc_client_draw_capture_math(f->scope, &f->error->detail.capture)))
        return false;
    f->error->selected_child = MC_CLIENT_LIVING_DRAW_CHILD_MATH;
    f->error->child = ld_site("in", "b", "(D)I", 0);
    if (f->scope->model.math == NULL)
        return ld_fail(f, MC_CLIENT_LIVING_DRAW_UNIMPLEMENTED,
                       "Falling Block reached defining Math namespace");
    if (mc_math_classes_ensure(f->scope->model.math, &f->error->detail.math) != MC_MATH_CLASS_OK)
        return ld_fail(f, MC_CLIENT_LIVING_DRAW_CHILD_FAILED, "Falling Block Math active use");
    if (!ld_fp(f))
        return false;
    *out = mc_math_floor_double(value);
    f->error->selected_child = MC_CLIENT_LIVING_DRAW_CHILD_NONE;
    f->error->child = (mc_client_graphics_site){.pc = -1};
    return true;
}

static bool falling_block(ld_frame *f, const mc_block **out) {
    mc_registry_classes *registry = f->renderer->parent->classes->registry;
    mc_registry_block_m_view array;
    falling_at(f, 20);
    if (mc_registry_block_m_get(registry, &array, &f->error->detail.registry) != MC_REGISTRY_OK)
        goto failed;
    falling_at(f, 24);
    if (f->actor == NULL)
        return ld_null(f, "Falling Block null carried Block ID receiver");
    const int32_t id = f->actor->falling.a;
    falling_at(f, 27);
    if (mc_registry_block_m_at(&array, id, out, &f->error->detail.registry) == MC_REGISTRY_OK)
        return true;
failed:
    f->error->selected_child = MC_CLIENT_LIVING_DRAW_CHILD_REGISTRY;
    ld_registry_classify(f, registry, &f->error->detail.registry);
    return ld_fail(f, MC_CLIENT_LIVING_DRAW_CHILD_FAILED, "Falling Block actual UU.m array access");
}

static bool falling_entered(mc_client_draw_scope *scope, mc_client_managed_renderer *renderer,
                            mc_entity *actor, double x, double y, double z, float yaw,
                            float partial, mc_client_graphics_site caller,
                            mc_client_living_draw_error *error, bool bridge) {
    (void)yaw;
    (void)partial;
    if (error == NULL)
        return false;
    mc_client_living_draw_error_init(error);
    error->caller = caller;
    ld_frame f = {scope, renderer, actor, error};
    if (scope == NULL || renderer == NULL || renderer->source_class == NULL ||
        strcmp(renderer->source_class, "gn") != 0)
        return ld_fail(&f, MC_CLIENT_LIVING_DRAW_ARGUMENT, "Falling Block native GN receiver");
    if (bridge) {
        ld_at(&f, "gn", "a", "(Lsn;DDDFF)V", 2);
        if (!ld_cast_actor(&f, MC_ENTITY_CLASS_KIND_FALLING_SAND,
                           "Falling Block bridge actual JU checkcast"))
            return false;
        error->parent = ld_site("gn", "a", "(Lsn;DDDFF)V", 14);
    }
    falling_at(&f, 0);
    if (!ld_display(&f,
                    mc_client_display_source_push(scope->model.display, &error->detail.display)))
        return false;
    falling_at(&f, 4);
    if (!ld_fp(&f))
        return false;
    falling_at(&f, 11);
    if (!ld_display(&f, mc_client_display_source_translate(scope->model.display, at_narrow(x),
                                                           at_narrow(y), at_narrow(z),
                                                           &error->detail.display)))
        return false;
    falling_at(&f, 17);
    if (!ld_texture(&f, &terrain, 17))
        return false;
    const mc_block *block;
    if (!falling_block(&f, &block))
        return false;
    falling_at(&f, 31);
    /* Actual JU.k reads this same receiver's Entity.World and returns it.
     * A returned NULL is not dereferenced until CV's later brightness child. */
    mc_world_runtime *const world = actor->base.world;
    if (!ld_capture(&f, mc_client_draw_capture_world(scope, world, &error->detail.capture)))
        return false;
    falling_at(&f, 39);
    if (!ld_display(&f, mc_client_display_source_lighting_enable(scope->model.display, false,
                                                                 &error->detail.display)))
        return false;
    mc_client_render_blocks *const fields = renderer->own_blocks;
    int32_t bx, by, bz;
    if (!falling_floor(&f, actor->base.x, 54, &bx) || !falling_floor(&f, actor->base.y, 61, &by) ||
        !falling_floor(&f, actor->base.z, 68, &bz))
        return false;
    falling_at(&f, 71);
    if (fields == NULL)
        return ld_null(&f, "Falling Block null captured CV receiver");
    if (!ld_capture(&f, mc_client_draw_capture_graphics(scope, &error->detail.capture)))
        return false;
    mc_cv_context *cv = mc_client_draw_inventory_workspace(scope, &error->capture_failure);
    if (cv == NULL)
        return ld_fail(&f, MC_CLIENT_LIVING_DRAW_CHILD_FAILED, error->capture_failure.operation);
    *cv = (mc_cv_context){.fields = fields,
                          .world = world,
                          .registry = renderer->parent->classes->registry,
                          .models = renderer->parent->classes->models,
                          .graphics = scope->model.graphics,
                          .display = scope->model.display};
    error->selected_child = MC_CLIENT_LIVING_DRAW_CHILD_INVENTORY_BLOCK;
    error->detail.inventory = cv;
    if (!mc_cv_falling_draw(cv, block, world, bx, by, bz)) {
        error->child = (mc_client_graphics_site){
            cv->failure.source_class, cv->failure.source_method, cv->failure.source_descriptor,
            (int32_t)cv->failure.source_pc};
        if (!cv->failure.native_policy &&
            cv->failure.status == MC_CLIENT_RENDER_GLOBAL_NULL_REFERENCE)
            return ld_null(&f, cv->failure.operation);
        if (cv->exception_class != NULL) {
            error->throwable = MC_CLIENT_LIVING_DRAW_EXCEPTION;
            error->source_exception = true;
            error->exception_class = cv->exception_class;
        } else if (!cv->failure.native_policy &&
                   cv->failure.registry.status == MC_REGISTRY_INDEX_OUT_OF_RANGE) {
            error->throwable = MC_CLIENT_LIVING_DRAW_EXCEPTION;
            error->source_exception = true;
            error->exception_class = "java/lang/ArrayIndexOutOfBoundsException";
        } else if (!cv->failure.native_policy &&
                   cv->failure.graphics.status == MC_CLIENT_GRAPHICS_SOURCE_ILLEGAL_STATE) {
            error->throwable = MC_CLIENT_LIVING_DRAW_EXCEPTION;
            error->source_exception = true;
            error->exception_class = "java/lang/IllegalStateException";
        }
        return ld_fail(&f, MC_CLIENT_LIVING_DRAW_CHILD_FAILED, cv->failure.operation);
    }
    falling_at(&f, 77);
    if (!ld_display(&f, mc_client_display_source_lighting_enable(scope->model.display, true,
                                                                 &error->detail.display)))
        return false;
    falling_at(&f, 80);
    if (!ld_display(&f, mc_client_display_source_pop(scope->model.display, &error->detail.display)))
        return false;
    error->state.matrix_popped = error->state.returned = true;
    error->selected_child = MC_CLIENT_LIVING_DRAW_CHILD_NONE;
    falling_at(&f, 83);
    return true;
}

bool mc_client_falling_draw_entered(mc_client_draw_scope *scope,
                                    mc_client_managed_renderer *renderer, mc_entity *actor,
                                    double x, double y, double z, float yaw, float partial,
                                    mc_client_graphics_site caller,
                                    mc_client_living_draw_error *error) {
    return falling_entered(scope, renderer, actor, x, y, z, yaw, partial, caller, error, true);
}

bool mc_client_falling_draw_typed_entered(mc_client_draw_scope *scope,
                                          mc_client_managed_renderer *renderer, mc_entity *actor,
                                          double x, double y, double z, float yaw, float partial,
                                          mc_client_graphics_site caller,
                                          mc_client_living_draw_error *error) {
    return falling_entered(scope, renderer, actor, x, y, z, yaw, partial, caller, error, false);
}
