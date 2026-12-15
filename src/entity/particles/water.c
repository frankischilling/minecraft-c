#include "particle_internal.h"

#include "../../world/runtime/material_movement_internal.h"
#include "../construction_internal.h"
#include "../living/travel_math_internal.h"
#include "../movement/movement_internal.h"
#include "../position_internal.h"
#include "mc/block/registry/runtime.h"
#include "mc/world/runtime/blocks.h"

static const char descriptor[] = "(Lfd;DDDDDD)V";

static bool constructor_fail(mc_particle_constructor_error *e, mc_entity_status status,
                             mc_particle_cause cause, const char *operation, const char *source,
                             unsigned int pc) {
    (void)mc_particle_constructor_fail(e, status, cause, operation, source, "<init>", pc);
    e->source_descriptor = source[0] == 'x' ? "(Lfd;DDD)V" : descriptor;
    e->item_pc = pc;
    return false;
}

static mc_entity_status random_status(mc_java_random_profile_status status) {
    switch (status) {
        case MC_JAVA_RANDOM_PROFILE_LIMIT:
            return MC_ENTITY_LIMIT;
        case MC_JAVA_RANDOM_PROFILE_ALLOCATION_FAILED:
            return MC_ENTITY_ALLOCATION_FAILED;
        case MC_JAVA_RANDOM_PROFILE_UNSUPPORTED_FP:
            return MC_ENTITY_UNSUPPORTED_FP;
        default:
            return MC_ENTITY_PROFILE_FAILED;
    }
}

static bool constructor_draw(mc_entity *p, mc_particle_constructor_error *e, const char *source,
                             unsigned int pc, double *value) {
    p->particle->item_native.item_pc = pc;
    e->random = mc_java_math_random(p->classes->profile, value);
    if (e->random != MC_JAVA_RANDOM_PROFILE_OK)
        return constructor_fail(e, random_status(e->random), MC_PARTICLE_RANDOM,
                                "Water particle actual Math.random", source, pc);
    e->constructor_random.math_values[e->constructor_random.math_count++] = *value;
    return true;
}

static float narrow(double value) {
    return _mm_cvtss_f32(_mm_cvtsd_ss(_mm_setzero_ps(), _mm_set_sd(value)));
}

static int32_t lifetime(double draw) {
    return mc_java_double_to_i32(mc_travel_ddiv(8.0, mc_travel_dadd(mc_travel_dmul(draw, .8), .2)));
}

static bool bubble_constructor(mc_entity *p, double vx, double vy, double vz,
                               mc_particle_constructor_error *e) {
    mc_particle_fields *f = &p->particle->fields;
    f->i = f->j = f->k = 1.0f;
    f->b = 32;
    mc_entity_source_size(p, .02f, .02f);
    p->particle->item_native.item_pc = 54;
    if (p->random == NULL)
        return constructor_fail(e, MC_ENTITY_STATE_ERROR, MC_PARTICLE_NULL_REFERENCE,
                                "Bubble null Random receiver", "cr", 54);
    const float size = mc_java_random_next_float(p->random);
    e->constructor_random.own_values[e->constructor_random.own_count++] = size;
    f->g = mc_travel_fmul(f->g, mc_travel_fadd(mc_travel_fmul(size, .6f), .2f));
    const double inputs[] = {vx, vy, vz};
    double *const velocities[] = {&p->base.velocity_x, &p->base.velocity_y, &p->base.velocity_z};
    const unsigned int draw_pc[] = {74, 99, 124};
    for (size_t axis = 0; axis < 3; ++axis) {
        const double scaled = mc_travel_dmul(inputs[axis], (double).2f);
        double draw;
        if (!constructor_draw(p, e, "cr", draw_pc[axis], &draw))
            return false;
        const float jitter = narrow(mc_travel_dsub(mc_travel_dmul(draw, 2.0), 1.0));
        *velocities[axis] = mc_travel_dadd(scaled, (double)mc_travel_fmul(jitter, .02f));
    }
    double draw;
    if (!constructor_draw(p, e, "cr", 146, &draw))
        return false;
    f->f = lifetime(draw);
    return true;
}

static bool splash_constructor(mc_entity *p, double vx, double vy, double vz,
                               mc_particle_constructor_error *e) {
    /* SY calls the XD constructor with zero velocity, then adjusts its result. */
    mc_particle_fields *f = &p->particle->fields;
    p->base.velocity_x = mc_travel_dmul(p->base.velocity_x, (double).3f);
    double draw;
    if (!constructor_draw(p, e, "xd", 26, &draw))
        return false;
    p->base.velocity_y = (double)mc_travel_fadd(mc_travel_fmul(narrow(draw), .2f), .1f);
    p->base.velocity_z = mc_travel_dmul(p->base.velocity_z, (double).3f);
    f->i = f->j = f->k = 1.0f;
    p->particle->item_native.item_pc = 75;
    if (p->random == NULL)
        return constructor_fail(e, MC_ENTITY_STATE_ERROR, MC_PARTICLE_NULL_REFERENCE,
                                "Rain particle null Random receiver", "xd", 75);
    int32_t texture;
    /* Bound four consumes exactly one private Random advance. */
    (void)mc_java_random_next_bounded(p->random, 4, &texture);
    f->b = 19 + texture;
    mc_entity_source_size(p, .01f, .01f);
    f->h = .06f;
    if (!constructor_draw(p, e, "xd", 100, &draw))
        return false;
    f->f = lifetime(draw);
    f->h = .04f;
    ++f->b;
    if (vy == 0.0 && (vx != 0.0 || vz != 0.0)) {
        p->base.velocity_x = vx;
        p->base.velocity_y = mc_travel_dadd(vy, .1);
        p->base.velocity_z = vz;
    }
    return true;
}

mc_entity_status mc_water_particle_construct_entered(mc_entity *p, mc_entity_class_kind kind,
                                                     mc_world_runtime *world, mc_math_classes *math,
                                                     double x, double y, double z, double vx,
                                                     double vy, double vz,
                                                     mc_math_classes **capture,
                                                     mc_particle_error *out) {
    if (out == NULL)
        return MC_ENTITY_INVALID_ARGUMENT;
    const bool bubble = kind == MC_ENTITY_CLASS_KIND_BUBBLE_PARTICLE;
    const char *source = bubble ? "cr" : "sy";
    mc_particle_constructor_error e = {.native_policy = true};
    const mc_entity_status entered =
        bubble || kind == MC_ENTITY_CLASS_KIND_SPLASH_PARTICLE
            ? mc_entity_constructor_begin(p, kind, world, "Water particle constructor",
                                          "Water particle World profile", &e.entity)
            : MC_ENTITY_INVALID_ARGUMENT;
    if (entered != MC_ENTITY_OK)
        (void)constructor_fail(&e, entered, MC_PARTICLE_OWNER, e.entity.operation, source, 0);
    else {
        const char *parent_caller = bubble ? "cr" : "xd";
        p->particle->item_native.item_pc = e.item_pc = bubble ? 13 : 10;
        if (mc_particle_construct_ancestor(p, world, x, y, z, bubble ? vx : 0.0, bubble ? vy : 0.0,
                                           bubble ? vz : 0.0, math, true, capture, &e)) {
            if ((_mm_getcsr() & 0xffc0u) != 0x1f80u)
                (void)constructor_fail(&e, MC_ENTITY_UNSUPPORTED_FP, MC_PARTICLE_OWNER,
                                       "Water particle constructor strict floating environment",
                                       parent_caller, bubble ? 59 : 21);
            else if (bubble ? bubble_constructor(p, vx, vy, vz, &e)
                            : splash_constructor(p, vx, vy, vz, &e)) {
                p->particle->item_native.item_pc = e.item_pc = bubble ? 162 : 69;
                e.source_class = source;
                e.source_method = "<init>";
                e.source_descriptor = descriptor;
                e.source_pc = e.item_pc;
            }
        }
        (void)mc_entity_constructor_finish(p, e.status, &e.entity);
    }
    mc_particle_constructor_error_publish(out, &e);
    return e.status;
}

static bool tick_result(mc_particle_error *e, mc_entity_status status, mc_particle_cause cause,
                        const char *operation, bool bubble, unsigned int pc) {
    e->status = status;
    e->cause = cause;
    e->operation = operation;
    e->source_class = bubble ? "cr" : "xd";
    e->source_method = "w_";
    e->source_descriptor = "()V";
    e->source_pc = e->tick_pc = pc;
    return status == MC_ENTITY_OK;
}

static void tick_null(mc_particle_error *e, const char *operation, bool bubble, unsigned int pc) {
    (void)tick_result(e, MC_ENTITY_STATE_ERROR, MC_PARTICLE_NULL_REFERENCE, operation, bubble, pc);
    e->throwable = MC_PARTICLE_SOURCE_EXCEPTION;
    e->source_exception = true;
    e->exception_class = "java/lang/NullPointerException";
    e->native_policy = false;
}

static void decrement_lifetime(mc_entity *p) {
    mc_particle_fields *f = &p->particle->fields;
    const int32_t old = f->f;
    f->f = mc_java_i32_sub(old, 1);
    if (old <= 0)
        p->base.be = true;
}

static mc_entity_status storage_status(mc_world_storage_status status) {
    switch (status) {
        case MC_WORLD_STORAGE_LIMIT:
            return MC_ENTITY_LIMIT;
        case MC_WORLD_STORAGE_ALLOCATION_FAILED:
            return MC_ENTITY_ALLOCATION_FAILED;
        case MC_WORLD_STORAGE_BUSY:
            return MC_ENTITY_BUSY;
        default:
            return MC_ENTITY_WORLD_FAILED;
    }
}

static bool surface(mc_entity *p, mc_registry_classes *registry, bool bubble,
                    mc_item_particle_tick_error *error) {
    mc_particle_error *e = &error->particle;
    mc_world_runtime *world = p->base.world;
    const unsigned int material_pc = bubble ? 113 : 178;
    const int32_t x = mc_math_floor_double(p->base.x);
    const int32_t y = mc_math_floor_double(p->base.y);
    const int32_t z = mc_math_floor_double(p->base.z);
    if (world == NULL) {
        tick_null(e, "Water particle null World receiver", bubble, material_pc);
        return false;
    }
    mc_material *material = NULL;
    const mc_world_storage_status queried =
        mc_world_runtime_material_get_detailed(world, x, y, z, &material, &error->material);
    if (queried != MC_WORLD_STORAGE_OK) {
        (void)tick_result(e, storage_status(queried), MC_PARTICLE_MATERIAL,
                          error->material.operation, bubble, material_pc);
        e->registry = error->material.registry;
        mc_particle_registry_classification(mc_world_runtime_registry(world), &e->registry,
                                            &e->throwable, &e->exception_class);
        e->native_policy = e->throwable == MC_PARTICLE_NO_THROWABLE;
        e->source_exception = e->throwable == MC_PARTICLE_SOURCE_EXCEPTION;
        return false;
    }
    if (bubble) {
        mc_material *water = NULL;
        mc_registry_classes *world_registry = mc_world_runtime_registry(world);
        if (registry == NULL)
            registry = world_registry;
        if (registry == NULL || registry != world_registry)
            return tick_result(e, MC_ENTITY_STATE_ERROR, MC_PARTICLE_OWNER,
                               "Bubble actual Material registry", true, 116);
        if (mc_registry_material_get(registry, MC_MATERIAL_g, &water, &e->registry) !=
            MC_REGISTRY_OK) {
            (void)tick_result(e, MC_ENTITY_STATE_ERROR, MC_PARTICLE_REGISTRY,
                              "Bubble actual Water Material", true, 116);
            mc_particle_registry_classification(registry, &e->registry, &e->throwable,
                                                &e->exception_class);
            e->native_policy = e->throwable == MC_PARTICLE_NO_THROWABLE;
            e->source_exception = e->throwable == MC_PARTICLE_SOURCE_EXCEPTION;
            return false;
        }
        if (material != water)
            p->base.be = true;
        decrement_lifetime(p);
        return true;
    }

    if (material == NULL) {
        tick_null(e, "Rain particle null Material receiver", false, 183);
        return false;
    }
    if (mc_material_d(material) || mc_material_a(material)) {
        const float top = (float)mc_java_i32_add(mc_math_floor_double(p->base.y), 1);
        world = p->base.world;
        const int32_t metadata_x = mc_math_floor_double(p->base.x);
        const int32_t metadata_y = mc_math_floor_double(p->base.y);
        const int32_t metadata_z = mc_math_floor_double(p->base.z);
        if (world == NULL) {
            tick_null(e, "Rain particle null metadata receiver", false, 231);
            return false;
        }
        int32_t metadata;
        const mc_world_storage_status read = mc_world_runtime_metadata_get(
            world, metadata_x, metadata_y, metadata_z, &metadata, &error->metadata);
        if (read != MC_WORLD_STORAGE_OK)
            return tick_result(e, storage_status(read), MC_PARTICLE_METADATA,
                               error->metadata.operation, false, 231);
        const float height = mc_travel_fsub(top, mc_material_fluid_height(metadata));
        if (p->base.y < (double)height)
            p->base.be = true;
    }
    return true;
}

mc_entity_status mc_water_particle_tick(mc_entity *p, mc_registry_classes *registry,
                                        const mc_entity_move_limits *limits,
                                        mc_item_particle_tick_error *error) {
    if (error == NULL)
        return MC_ENTITY_INVALID_ARGUMENT;
    mc_item_particle_tick_error_init(error);
    mc_particle_error *e = &error->particle;
    e->native_policy = true;
    const bool bubble = mc_entity_is_kind(p, MC_ENTITY_CLASS_KIND_BUBBLE_PARTICLE);
    if ((!bubble && !mc_entity_is_kind(p, MC_ENTITY_CLASS_KIND_SPLASH_PARTICLE)) ||
        p->particle == NULL) {
        (void)tick_result(e, MC_ENTITY_INVALID_ARGUMENT, MC_PARTICLE_OWNER,
                          "Water particle canonical storage", bubble, 0);
        return e->status;
    }
    if (p->phase != MC_ENTITY_READY || p->particle->item_native.tick_active) {
        (void)tick_result(
            e, p->particle->item_native.tick_active ? MC_ENTITY_BUSY : MC_ENTITY_INVALID_PHASE,
            MC_PARTICLE_OWNER, "Water particle inactive READY owner", bubble, 0);
        return e->status;
    }
    const mc_entity_status held = mc_entity_retain(p);
    if (held != MC_ENTITY_OK) {
        (void)tick_result(e, held, MC_PARTICLE_OWNER, "Water particle tick native hold", bubble, 0);
        return e->status;
    }
    p->particle->item_native.tick_active = true;
    p->base.aJ = p->base.x;
    p->base.aK = p->base.y;
    p->base.aL = p->base.z;
    if ((_mm_getcsr() & 0xffc0u) != 0x1f80u) {
        (void)tick_result(e, MC_ENTITY_UNSUPPORTED_FP, MC_PARTICLE_OWNER,
                          "Water particle strict floating environment", bubble, bubble ? 32 : 34);
        goto done;
    }
    p->base.velocity_y = bubble ? mc_travel_dadd(p->base.velocity_y, .002)
                                : mc_travel_dsub(p->base.velocity_y, (double)p->particle->fields.h);
    const mc_entity_status moved =
        mc_entity_move_in_place(p, registry, NULL, p->base.velocity_x, p->base.velocity_y,
                                p->base.velocity_z, limits, &error->movement);
    if (moved != MC_ENTITY_OK) {
        (void)tick_result(e, moved, MC_PARTICLE_MOVEMENT, error->movement.operation, bubble,
                          bubble ? 49 : 51);
        mc_particle_movement_exception(e, &error->movement, registry);
        goto done;
    }
    if ((_mm_getcsr() & 0xffc0u) != 0x1f80u) {
        (void)tick_result(e, MC_ENTITY_UNSUPPORTED_FP, MC_PARTICLE_OWNER,
                          "Water particle damping floating environment", bubble, bubble ? 60 : 62);
        goto done;
    }
    const double damping = bubble ? (double).85f : (double).98f;
    p->base.velocity_x = mc_travel_dmul(p->base.velocity_x, damping);
    p->base.velocity_y = mc_travel_dmul(p->base.velocity_y, damping);
    p->base.velocity_z = mc_travel_dmul(p->base.velocity_z, damping);
    if (!bubble) {
        decrement_lifetime(p);
        if (p->base.aX) {
            double draw;
            e->random = mc_java_math_random(p->classes->profile, &draw);
            if (e->random != MC_JAVA_RANDOM_PROFILE_OK) {
                (void)tick_result(e, random_status(e->random), MC_PARTICLE_RANDOM,
                                  "Rain particle ground Math.random", false, 115);
                goto done;
            }
            if (draw < .5)
                p->base.be = true;
            p->base.velocity_x = mc_travel_dmul(p->base.velocity_x, (double).7f);
            p->base.velocity_z = mc_travel_dmul(p->base.velocity_z, (double).7f);
        }
    }
    if (surface(p, registry, bubble, error))
        (void)tick_result(e, MC_ENTITY_OK, MC_PARTICLE_NONE, NULL, bubble, bubble ? 144 : 253);

done:
    p->particle->item_native.tick_pc = e->tick_pc;
    p->particle->item_native.tick_active = false;
    mc_entity_release(p);
    return e->status;
}
