#ifndef MC_ENTITY_MOB_TICK_INTERNAL_H
#define MC_ENTITY_MOB_TICK_INTERNAL_H
#include "../../../block/registry/registry_internal.h"
#include "../../../block/registry/runtime_internal.h"
#include "../../../world/runtime/construction_internal.h"
#include "../../../world/runtime/runtime_internal.h"
#include "../../arrow/internal.h"
#include "../../living/fields_internal.h"
#include "../../player/tick_math_internal.h"
#include "../internal.h"
#include "mc/block/registry/runtime.h"
#include "mc/core/java/java.h"
#include "mc/entity/mob/tick.h"
#include "mc/world/runtime/blocks.h"
#include "mc/world/runtime/environment.h"
#include "mc/world/runtime/queries.h"
#include "workspace_internal.h"

typedef struct mt_skeleton_fire_observation mt_skeleton_fire_observation;

typedef struct mc_mob_tick_scope {
    mc_entity *entity;
    mc_registry_classes *registry;
    mc_math_classes *math;
    mc_mob_tick_error *error;
    mc_mob_tick_child_workspace *child_workspace;
    const mc_entity_tick_limits *environment_limits;
    const mc_player_action_context *action_context;
    const mc_player_action_limits *action_limits;
    const mc_world_path_limits *path_limits;
    size_t work, max_work;
    bool hold_transferred;
    mc_entity **skeleton_arrow_output;
    mt_skeleton_fire_observation *skeleton_capture;
    mc_player_action_slime_contact *slime_contact;
} mc_mob_tick_scope;

/* Optional direct-component values only. Scalar identities own no occurrence;
 * constructor/final errors own no deferred child. Invoke bits name the reached
 * caller opcode, not proof that a null/native-rejected callee entered Source.
 * The separate Arrow output
 * is an owning occurrence, including actual NEW/failed-constructor prefixes. */
struct mt_skeleton_fire_observation {
    bool entered, returned, allocated, constructor_invoked, constructor_returned;
    bool eye_returned, actor_random_captured, actor_float_returned;
    bool sound_invoked, sound_returned, publication_invoked, publication_returned;
    bool publication_result, heading_invoked, heading_returned;
    bool cooldown_stored, facing_stored, attacking_stored;
    uintptr_t target_identity, arrow_identity, constructor_world_identity;
    uintptr_t sound_world_identity, publication_world_identity, actor_random_identity;
    float distance, eye_height, lift, actor_float, sound_volume, sound_pitch;
    double dx, dz, dy, heading_x, heading_y, heading_z;
    float heading_speed, heading_spread;
    mc_java_random actor_random_before, actor_random_after;
    /* Actual constructor-result stores before FR59, valid under
     * constructor_returned. Angles: yaw, pitch, previous yaw, previous pitch. */
    double constructor_motion[3];
    float constructor_angles[4];
    int32_t constructor_j;
    mc_arrow_heading_arguments constructor_arguments, final_arguments;
    mc_arrow_error constructor, final_heading;
};

bool mc_mob_tick_behavior(mc_mob_tick_scope *);
bool mc_entity_mob_environment_entered(mc_mob_tick_scope *, mc_entity_tick_error *);
bool mc_entity_mob_action_entered(mc_mob_tick_scope *, mc_player_action_error *);

void mt_at(mc_mob_tick_scope *, const char *, const char *, const char *, unsigned int);
bool mt_fail(mc_mob_tick_scope *, mc_entity_status, const char *);
bool mt_null(mc_mob_tick_scope *, const char *);
bool mt_fp(mc_mob_tick_scope *);
bool mt_math(mc_mob_tick_scope *);
void mt_registry_classify(mc_mob_tick_scope *, const mc_registry_error *);
bool mt_brightness_fail(mc_mob_tick_scope *, const char *);
bool mt_work(mc_mob_tick_scope *);
bool mt_int(mc_mob_tick_scope *, int32_t, int32_t *);
bool mt_float(mc_mob_tick_scope *, float *);
bool mt_world(mc_mob_tick_scope *, mc_world_runtime **);
bool mt_nearest(mc_mob_tick_scope *, double, mc_entity **);
bool mt_brightness(mc_mob_tick_scope *, float *);
bool mt_sound(mc_mob_tick_scope *, const char *, float, float);
bool mt_literal(mc_mob_tick_scope *, const char *, const mc_registry_string **);
bool mt_sound_prepared(mc_mob_tick_scope *, mc_world_runtime *, const mc_registry_string *, float,
                       float);
bool mt_particle_prepared(mc_mob_tick_scope *, mc_world_runtime *, const mc_registry_string *,
                          double, double, double, double, double, double);
bool mt_particle(mc_mob_tick_scope *, const char *, double, double, double, double, double, double);
bool mt_look(mc_mob_tick_scope *, mc_entity *, float, float);
bool mt_eye(mc_mob_tick_scope *, mc_entity *, float *);
bool mt_visible(mc_mob_tick_scope *, mc_entity *, bool *);
bool mt_path_request(mc_mob_tick_scope *, mc_world_runtime *, mc_entity *target, bool to_entity,
                     int32_t x, int32_t y, int32_t z, float range, unsigned int store_pc);
bool mt_path_get(mc_mob_tick_scope *, mc_path **);
bool mt_path_store(mc_mob_tick_scope *, mc_path *);
bool mt_path_present(mc_mob_tick_scope *, bool *);
bool mt_path_failed(mc_mob_tick_scope *, const mc_path_error *, const char *);
bool mt_follow_path(mc_mob_tick_scope *, int32_t foot_y, bool water, bool lava);
bool mt_path_cleanup_entered(mc_entity *, mc_mob_tick_error *);
bool mt_watch_byte(mc_mob_tick_scope *, int32_t, int8_t *);
bool mt_watch_byte_set(mc_mob_tick_scope *, int32_t, int8_t);
bool mt_watch_int_set(mc_mob_tick_scope *, int32_t, int32_t);
bool mt_watch_string(mc_mob_tick_scope *, int32_t, const mc_player_string **);
bool mt_target_get(mc_mob_tick_scope *, bool, mc_entity **);
bool mt_target_store(mc_mob_tick_scope *, bool, mc_entity *);
bool mt_water(mc_mob_tick_scope *, bool *);
bool mt_lava(mc_mob_tick_scope *, bool *);
bool mt_kill(mc_mob_tick_scope *);
bool mt_living_w(mc_mob_tick_scope *);
bool mt_concrete_w(mc_mob_tick_scope *);
bool mt_concrete_o(mc_mob_tick_scope *);
bool mt_creature(mc_mob_tick_scope *);
bool mt_monster_attack(mc_mob_tick_scope *, mc_entity *target, float distance);
bool mt_skeleton_attack(mc_mob_tick_scope *, mc_entity *target, float distance);
/* Same runner/admission as the real Mob entry. owned_arrow, when present,
 * starts NULL and receives this call's actual allocation occurrence even on
 * failed construction. Capture/error/slot must be mutually disjoint and
 * disjoint from all owners. NULL outputs still execute the same body. */
mc_entity_status mt_skeleton_component(mc_entity *, mc_registry_classes *, mc_math_classes *,
                                       const mc_mob_tick_limits *, mc_entity *target,
                                       float distance, mc_entity **owned_arrow,
                                       mt_skeleton_fire_observation *, mc_mob_tick_error *);
bool mt_attack_hurt(mc_mob_tick_scope *, mc_entity *target, int32_t amount);
bool mt_wolf_attack(mc_mob_tick_scope *, mc_entity *target, float distance);
mc_entity_status mt_wolf_attack_component(mc_entity *, mc_registry_classes *, mc_math_classes *,
                                          const mc_mob_tick_limits *, mc_entity *target,
                                          float distance, mc_mob_tick_error *);
mc_entity_status mt_monster_component(mc_entity *, mc_registry_classes *, mc_math_classes *,
                                      const mc_mob_tick_limits *, mc_entity *target, float distance,
                                      mc_mob_tick_error *);
bool mt_creeper_attack(mc_mob_tick_scope *, mc_entity *unused_target, float distance);
bool mt_creeper_unseen(mc_mob_tick_scope *, mc_entity *unused_target, float distance);
mc_entity_status mt_creeper_component(mc_entity *, mc_registry_classes *, mc_math_classes *,
                                      const mc_mob_tick_limits *, mc_entity *target, float distance,
                                      bool unseen, mc_mob_tick_error *);
bool mt_slime_behavior(mc_mob_tick_scope *);
bool mt_slime_contact(mc_mob_tick_scope *, mc_entity *);
mc_entity_status mt_slime_contact_component(mc_entity *, mc_entity *, mc_registry_classes *,
                                            mc_math_classes *, int8_t,
                                            mc_player_action_slime_contact *);
bool mt_slime_contact_cleanup_entered(mc_entity *, mc_mob_tick_error *);
bool mt_slime_contact_retire(mc_player_action_slime_contact *);
void mt_slime_contact_discard(mc_player_action_slime_contact *);
bool mt_squid_behavior(mc_mob_tick_scope *);
bool mt_wolf_behavior(mc_mob_tick_scope *);
bool mt_despawn(mc_mob_tick_scope *);
bool mt_base_behavior(mc_mob_tick_scope *);
bool mt_wolf_tail(mc_mob_tick_scope *);
bool mt_wolf_action_tail(mc_mob_tick_scope *);
bool mt_wolf_tame_entered(mc_mob_tick_scope *, bool);
/* Closed Source components using the real runner's admission/holds/cleanup.
 * action_component executes only GI.o4..186 after the unexecuted superclass;
 * tame_component executes the distinct actual GI.d(Z)V body. */
mc_entity_status mt_wolf_action_component(mc_entity *, mc_registry_classes *, mc_math_classes *,
                                          const mc_mob_tick_limits *, mc_mob_tick_error *);
mc_entity_status mt_wolf_tame_component(mc_entity *, mc_registry_classes *, mc_math_classes *,
                                        const mc_mob_tick_limits *, bool, mc_mob_tick_error *);

bool mt_squid_action_tail(mc_mob_tick_scope *);
bool mt_chicken_action_tail(mc_mob_tick_scope *);

static inline mc_living_entity_fields *mt_fields(mc_mob_tick_scope *s) {
    return mc_entity_living_fields(s->entity);
}

static inline double mt_sqrt(double x) {
    return _mm_cvtsd_f64(_mm_sqrt_sd(_mm_setzero_pd(), _mm_set_sd(x)));
}
#endif
