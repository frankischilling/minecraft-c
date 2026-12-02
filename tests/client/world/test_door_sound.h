/* Prepared real N/World receivers enter unchanged auxiliary and sound bodies.
 * Only the ordinary downstream WorldAccess sound listener is an observer. */
#include "core/java/random_profile_internal.h"

#include <inttypes.h>

typedef struct door_sound_observer {
    unsigned int sounds;
    char name[32];
    uint64_t x, y, z;
    uint32_t volume, pitch;
} door_sound_observer;

static mc_world_storage_status door_sound_observed(void *context, mc_world_runtime *world,
                                                   const mc_registry_string *name, double x,
                                                   double y, double z, float volume, float pitch,
                                                   mc_world_storage_error *error) {
    (void)world;
    (void)error;
    door_sound_observer *o = context;
    mc_registry_string_view view;
    if (!mc_registry_string_read(name, &view) || view.length >= sizeof(o->name))
        return MC_WORLD_STORAGE_INVALID_ARGUMENT;
    for (size_t i = 0; i < view.length; ++i)
        o->name[i] = (char)view.units[i];
    o->name[view.length] = 0;
    ++o->sounds;
    memcpy(&o->x, &x, sizeof(x));
    memcpy(&o->y, &y, sizeof(y));
    memcpy(&o->z, &z, sizeof(z));
    memcpy(&o->volume, &volume, sizeof(volume));
    memcpy(&o->pitch, &pitch, sizeof(pitch));
    return MC_WORLD_STORAGE_OK;
}

static bool door_sound_controls(mc_client_render_engine_classes *graphics, mc_world_runtime *world,
                                mc_java_random_profile *profile) {
    static const struct {
        int64_t math, random;
        int32_t x, y, z, data;
        unsigned int fault;
    } cases[] = {{0, 42, 3, 64, 5, 0, 0},
                 {4096, 43, 3, 64, 5, 4, 0},
                 {4096, -1, INT32_MAX, INT32_MIN, -16777217, INT32_MIN, 0},
                 {0, INT64_MAX, INT32_MIN, INT32_MAX, 16777217, INT32_MAX, 0},
                 {0, 42, 3, 64, 5, 0, 1},
                 {4096, 42, 3, 64, 5, 0, 1},
                 {4096, 42, 3, 64, 5, 0, 2},
                 {4096, 42, 3, 64, 5, 0, 3},
                 {0, 42, 3, 64, 5, 0, 3},
                 {0, 42, 3, 64, 5, 4, 0}};

    bool result = false;
    mc_client_render_global *owner = NULL;
    mc_client_render_global_error *error = calloc(1, sizeof(*error));
    mc_world_access *listener = NULL, *identity = NULL;
    mc_world_access_failure captured = {0};
    mc_java_random *const original_random = world->fields.r;
    const mc_java_random saved_random = *original_random;
    mc_world_reference_list *const original_list = world->fields.u;
    const size_t original_memberships = world->world_accesses.count;
    door_sound_observer observed = {0};
    double unused;
    CHECK(error != NULL && original_memberships == 0 &&
          mc_java_math_random(profile, &unused) == MC_JAVA_RANDOM_PROFILE_OK);
    const uint64_t saved_math = atomic_load(&profile->math->state);
    CHECK(mc_client_render_global_allocate(graphics, NULL, &owner, error) ==
              MC_CLIENT_RENDER_GLOBAL_OK &&
          mc_render_global_access_create(owner, &owner->access, error) ==
              MC_CLIENT_RENDER_GLOBAL_OK &&
          mc_render_global_access_source_add(owner->access, world, error) ==
              MC_CLIENT_RENDER_GLOBAL_OK);
    identity = world->world_accesses.entries[0];
    CHECK(mc_render_global_access_source_remove(owner->access, world, error) ==
          MC_CLIENT_RENDER_GLOBAL_OK);
    const mc_world_access_callbacks callbacks = {.sound = door_sound_observed};
    CHECK(mc_world_access_create(&callbacks, &observed, &listener, NULL) == MC_WORLD_STORAGE_OK &&
          mc_world_runtime_add_world_access(world, listener, NULL) == MC_WORLD_STORAGE_OK);
    for (size_t mode = 0; mode < COUNT(cases); ++mode) {
        mc_java_random math;
        mc_java_random_seed(&math, cases[mode].math);
        atomic_store(&profile->math->state, math.state);
        mc_java_random_reseed(original_random, cases[mode].random);
        world->fields.r = cases[mode].fault == 1 ? NULL : original_random;
        world->fields.u = cases[mode].fault == 3 ? NULL : original_list;
        owner->fields.k = cases[mode].fault == 2 ? NULL : world;
        observed = (door_sound_observer){0};
        mc_world_storage_error cause = {0};
        mc_world_access_failure failure = {0};
        const mc_world_storage_status status = mc_world_access_call_auxiliary(
            identity, world, NULL, 1003, cases[mode].x, cases[mode].y, cases[mode].z,
            cases[mode].data, &cause, &failure);
        world->fields.r = original_random;
        world->fields.u = original_list;
        const bool failed = cases[mode].fault != 0;
        CHECK((status != MC_WORLD_STORAGE_OK) == failed && observed.sounds == (failed ? 0u : 1u));
        if (failed) {
            const unsigned int pc = mode == 4   ? 598u
                                    : mode == 5 ? 549u
                                    : mode == 6 ? 4u
                                    : mode == 7 ? 558u
                                                : 607u;
            const char *exception = NULL;
            CHECK(failure.receipt != NULL && failure.render_global != NULL &&
                  failure.render_global->source_pc == pc && !failure.render_global->native_policy &&
                  mc_world_access_failure_source_exception(&failure, &exception) &&
                  strcmp(exception, "java/lang/NullPointerException") == 0);
            if (cases[mode].fault == 3)
                CHECK(failure.render_global->child.pc == 9 &&
                      failure.render_global->auxiliary_world != NULL &&
                      failure.render_global->auxiliary_world->world_access_source_fault ==
                          MC_WORLD_ACCESS_SOURCE_FAULT_NULL_SIZE_LIST);
            if (mode == 4)
                CHECK(mc_world_access_failure_retain(&failure, &captured) == MC_WORLD_STORAGE_OK);
        }
        printf("DOOR_SOUND %zu %u %u %s %016" PRIx64 " %016" PRIx64 " %016" PRIx64 " %08" PRIx32
               " %08" PRIx32 " %" PRIu64 " %" PRIu64 "\n",
               mode, failed ? 1u : 0u, observed.sounds, observed.sounds == 0 ? "-" : observed.name,
               observed.x, observed.y, observed.z, observed.volume, observed.pitch,
               atomic_load(&profile->math->state), original_random->state);
    }
    atomic_store(&profile->math->state, saved_math);
    CHECK(captured.render_global != NULL && captured.render_global->source_pc == 598 &&
          mc_render_global_access_retire(&owner->access, error) == MC_CLIENT_RENDER_GLOBAL_BUSY);
    mc_world_access_failure_release(&captured);
    result = true;
cleanup:
    world->fields.r = original_random;
    world->fields.u = original_list;
    *original_random = saved_random;
    mc_world_access_failure_release(&captured);
    if (listener != NULL) {
        bool removed = false;
        if (mc_world_runtime_remove_world_access(world, listener, &removed, NULL) !=
                MC_WORLD_STORAGE_OK ||
            !removed || mc_world_access_free(listener, NULL) != MC_WORLD_STORAGE_OK)
            result = false;
    }
    if (owner != NULL) {
        owner->fields.k = NULL;
        if (owner->access != NULL &&
            (mc_render_global_access_detach_all(owner->access, error) !=
                 MC_CLIENT_RENDER_GLOBAL_OK ||
             mc_render_global_access_retire(&owner->access, error) != MC_CLIENT_RENDER_GLOBAL_OK))
            result = false;
        if (mc_client_render_global_release(&owner, error) != MC_CLIENT_RENDER_GLOBAL_OK)
            result = false;
    }
    if (world->world_accesses.count != original_memberships)
        result = false;
    free(error);
    return result;
}
