#ifndef MC_ITEM_USE_USE_H
#define MC_ITEM_USE_USE_H

#include "mc/block/registry/runtime.h"
#include "mc/core/java/java.h"
#include "mc/core/math/classes.h"
#include "mc/item/stack/stack.h"
#include "mc/world/runtime/runtime.h"

typedef struct mc_entity mc_entity;
typedef struct mc_item mc_item;
typedef struct mc_item_use_call mc_item_use_call;
typedef struct mc_tile_entity mc_tile_entity;
typedef struct mc_tile_entity_classes mc_tile_entity_classes;
typedef struct mc_tile_entity_class_literal mc_tile_entity_class_literal;
typedef struct mc_world_mutation_error mc_world_mutation_error;
typedef struct mc_world_runtime_acquisition_error mc_world_runtime_acquisition_error;
typedef struct mc_world_material_error mc_world_material_error;
typedef struct mc_live_tile_entity_error mc_live_tile_entity_error;
typedef struct mc_world_placement_error mc_world_placement_error;
typedef struct mc_player_statistic_error mc_player_statistic_error;
typedef struct mc_item_combat_error mc_item_combat_error;
typedef struct mc_world_solid_support_error mc_world_solid_support_error;
typedef struct mc_world_nearby_error mc_world_nearby_error;
typedef struct mc_inventory_consume_error mc_inventory_consume_error;
typedef struct mc_arrow_error mc_arrow_error;
typedef struct mc_entity_error mc_entity_error;
typedef struct mc_world_entity_error mc_world_entity_error;
typedef struct mc_world_movement_error mc_world_movement_error;

/* Passive reached QZ.a observations. arrow borrows the actual NEW allocation,
 * including RAW/failed constructor prefixes, through checked call retirement.
 * Publication acquires its separate ordinary World occurrence. */
typedef struct mc_item_use_bow_state {
    bool entered, inventory_returned, consumed;
    bool item_random_captured, sound_invoked, sound_returned, remote_read, remote;
    bool allocated, constructor_invoked, constructor_returned;
    bool publication_invoked, publication_returned, publication_result;
    bool count_stored, slot_cleared;
    int32_t arrow_id, slot, count_before, count_after;
    uintptr_t inventory_identity;
    mc_java_random item_random_before, item_random_after;
    float item_random_value;
    mc_entity *arrow;
} mc_item_use_bow_state;

/* Reached HU placement prefix. Suppression is a pair of source stores, not
 * native cleanup: a failed setter leaves the actual World.o value untouched. */
typedef struct mc_item_use_door_state {
    bool entered, negative_door, positive_door, flipped;
    bool suppression_set, suppression_cleared;
    bool lower_setter_returned, lower_setter_value;
    bool upper_setter_returned, upper_setter_value;
    bool lower_notification_returned, upper_notification_returned;
    int32_t direction, offset_x, offset_z, negative_solid, positive_solid;
} mc_item_use_door_state;

typedef enum mc_item_use_status {
    MC_ITEM_USE_OK,
    MC_ITEM_USE_ARGUMENT,
    MC_ITEM_USE_BUSY,
    MC_ITEM_USE_ALLOCATION,
    MC_ITEM_USE_LIMIT,
    MC_ITEM_USE_REGISTRY,
    MC_ITEM_USE_STACK,
    MC_ITEM_USE_WORLD,
    MC_ITEM_USE_PLAYER,
    MC_ITEM_USE_SOURCE_NULL,
    MC_ITEM_USE_SOURCE_INDEX,
    MC_ITEM_USE_UNSUPPORTED,
    MC_ITEM_USE_FLOATING,
    MC_ITEM_USE_SOURCE_CAST,
    MC_ITEM_USE_MATH
} mc_item_use_status;

typedef struct mc_item_use_site {
    const char *class_name, *method, *descriptor;
    unsigned int pc;
} mc_item_use_site;

/* Value projection of the reached real DC Sign callback. The supplying bridge
 * retains its complete client child through checked Item/controller retirement;
 * this neutral record owns no GUI pointer and never borrows an ambient error. */
typedef struct mc_item_use_sign_error {
    mc_item_use_status status;
    const char *operation, *exception_class;
    mc_item_use_site site, child;
    bool native_policy, source_exception, source_error;
} mc_item_use_sign_error;

typedef mc_item_use_status (*mc_item_use_sign_callback)(void *context, mc_entity *actual_dc,
                                                        mc_tile_entity *nullable_sign,
                                                        mc_item_use_sign_error *error);

typedef struct mc_item_use_context {
    mc_math_classes *math;
    mc_world_runtime_classes *world_code_classes;
    void *sign_context;
    mc_item_use_sign_callback sign;
} mc_item_use_context;

typedef struct mc_item_use_error {
    mc_item_use_status status;
    const char *operation, *exception_class;
    mc_item_use_site site, child;
    bool native_policy, source_exception, source_error;
    /* Positive value witness from the actual acquiring World block getter's
     * null provider invocation. Bounds/native admission leave it false. */
    bool query_provider_null;
    mc_registry_error registry;
    mc_math_class_error math;
    mc_item_stack_status stack;
    mc_world_storage_error world;
    const mc_world_runtime_acquisition_error *acquisition;
    /* VC's actual FD.f14 and FD.b174 children, beside the complete acquisition
     * from the same reached getter. Each borrows this retained call. */
    const mc_world_material_error *material;
    const mc_live_tile_entity_error *tile;
    const mc_item_use_sign_error *sign;
    const mc_world_placement_error *placement;
    const mc_world_mutation_error *mutation, *sound;
    const mc_player_statistic_error *statistic;
    /* Reached LA147/YE130 child, including its completed Stack mutation prefix and
     * nested broken-statistic cause. Borrows this call through retirement. */
    const mc_item_combat_error *durability;
    /* Latest reached Dye/Bed FD.h child and its explicit acquisition descendants.
     * These borrow this call; no ambient World error is consulted. */
    const mc_world_solid_support_error *support;
    const mc_world_nearby_error *support_access;
    /* Exact entered Bow children, owned by this retained use call. */
    const mc_inventory_consume_error *bow_inventory;
    const mc_arrow_error *bow_arrow;
    const mc_entity_error *bow_entity;
    const mc_world_entity_error *bow_publication;
    const mc_world_movement_error *bow_sound;
    /* A separate native retention/retirement cause never overwrites the
     * reached Source failure. Views borrow the retained call until retire. */
    mc_world_storage_error cleanup;
    mc_registry_error cleanup_registry;
    mc_math_class_error cleanup_math;
    size_t retained_producers;
} mc_item_use_error;

typedef struct mc_item_use_state {
    mc_registry_classes *registry;
    mc_math_classes *math;
    mc_item_stack *stack, *result_stack;
    /* Actual BZ new8 owner, including a RAW constructor-failure prefix.
     * Borrows this call; on success it aliases the distinct result_stack. */
    mc_item_stack *allocated_stack;
    mc_world_runtime *world;
    mc_entity *player;
    const mc_item *item;
    const mc_block *captured_block;
    const mc_item_use_error *error;
    /* The actual IZ virtual invocation, captured before its child. An
     * interrupted child leaves its inner error intact; late IZ failures use
     * their own current site and leave wrapper_interrupted false. */
    mc_item_use_site wrapper_invocation;
    bool wrapper_interrupted;
    int32_t x, y, z, face;
    int32_t target_x, target_y, target_z, target_face;
    int32_t id, block_id, damage, metadata, count_before, count_after;
    double sound_x, sound_y, sound_z;
    float volume, pitch;
    unsigned int source_pc;
    bool in_air, active, returned, result;
    bool item_resolved, snow, count_read, ceiling_checked;
    bool predicate_entered, predicate_returned, can_place;
    bool metadata_returned, setter_returned, setter_value;
    bool placed_face_returned, placed_by_returned;
    bool sound_returned, count_stored, statistic_entered, statistic_returned;
    bool healing_entered, healing_returned, bowl_captured;
    /* Passive LP observations; ordinary setter false does not shortcircuit. */
    int32_t bed_direction, bed_head_x, bed_head_z;
    bool bed_foot_setter_returned, bed_foot_setter_value;
    bool bed_head_setter_returned, bed_head_setter_value;
    /* Passive VC observations. The getter owns its nullable result through
     * retirement; canonical cast literals are protected by sign_classes. */
    mc_material *sign_material;
    mc_tile_entity *sign_tile;
    mc_tile_entity_classes *sign_classes;
    const mc_tile_entity_class_literal *sign_expected_class, *sign_actual_class;
    float sign_yaw;
    bool sign_material_returned, sign_solid, sign_standing;
    bool sign_tile_entered, sign_tile_returned, sign_cast_returned;
    bool sign_callback_entered, sign_callback_returned;
    mc_item_use_bow_state bow;
    mc_item_use_door_state door;
    mc_item_use_status status;
} mc_item_use_state;

/* Synchronous actual client IZ wrappers, on genuine live/exclusive Stack and
 * Registry storage. The Registry is the actual IZ/GM code namespace, never a
 * substitute derived from a nullable World. No READY/provenance gate is added
 * to Source Stack reads. NULL Stack/World/Player are inspected only where the
 * reached bytecode requires them. Unimplemented real virtual overrides stop
 * at that dispatch after preserving its already executed prefix.
 *
 * out is required, initially NULL and disjoint from every input/error. Native
 * admission/allocation failure preserves it. A reached call is published even
 * on Source failure and owns its exact Stack/Registry, reached World/Player,
 * callback producers and child diagnostics until checked retirement. Its
 * borrowed dependency graph must remain live and exclusive. Returned in-air
 * result_stack owns a separate call hold, including when it aliases stack;
 * retain it before retirement if it must outlive this call. No rollback,
 * implicit cleanup, World tick, statistic flush or invented callback occurs. */
mc_item_use_status mc_item_use_on_block_begin(mc_registry_classes *, mc_item_stack *, mc_entity *,
                                              mc_world_runtime *, int32_t x, int32_t y, int32_t z,
                                              int32_t face, mc_item_use_call **out,
                                              mc_item_use_error *);
/* Same IZ wrapper with explicit defining code/callback capabilities. Context
 * fields are copied by value. LP/VC retain and activate Math only at IN37/125,
 * after their respective prefixes. Nonnull VC checkcast177 borrows the supplied
 * defining World/Tile namespace, never one inferred from World/Tile operands.
 * NULL casts allocate no namespace. The real DC callback is consulted only at
 * VC190; a missing bridge is a reached native refusal after placement/count.
 * Keep unentered capabilities live through the synchronous call, and every
 * supplying callback child live through checked retirement. Reached Math/Tile
 * occurrences and stable value diagnostics belong to the returned call. */
mc_item_use_status
mc_item_use_on_block_with_context_begin(mc_registry_classes *, mc_item_stack *, mc_entity *,
                                        mc_world_runtime *, int32_t x, int32_t y, int32_t z,
                                        int32_t face, const mc_item_use_context *,
                                        mc_item_use_call **out, mc_item_use_error *);
mc_item_use_status mc_item_use_in_air_begin(mc_registry_classes *, mc_item_stack *,
                                            mc_world_runtime *, mc_entity *, mc_item_use_call **out,
                                            mc_item_use_error *);
/* The Bow's living-shooter Arrow constructor uses this Math namespace on a
 * local shot. Other use-in-air paths can still be called without a context. */
mc_item_use_status mc_item_use_in_air_with_context_begin(mc_registry_classes *, mc_item_stack *,
                                                         mc_world_runtime *, mc_entity *,
                                                         const mc_item_use_context *,
                                                         mc_item_use_call **out,
                                                         mc_item_use_error *);
bool mc_item_use_inspect(const mc_item_use_call *, mc_item_use_state *out);
/* Busy/failure leaves remaining ownership in *call and reports cleanup
 * separately from the immutable Source error. Success consumes and NULLs it. */
mc_item_use_status mc_item_use_retire(mc_item_use_call **call, mc_item_use_error *);

#endif
