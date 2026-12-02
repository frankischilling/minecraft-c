#ifndef MC_INVENTORY_PLAYER_SOURCE_INTERNAL_H
#define MC_INVENTORY_PLAYER_SOURCE_INTERNAL_H

#include "mc/inventory/player.h"

/* Actual client IX.a(I,IZ)V over its constructor-owned main36/armor4 arrays.
 * Capture main, read its length7 even for a negative slot, subtract that
 * length14 before capturing armor, then null/bounds-check the selected store24.
 * Native owner/active/side refusals have no source frame; the containing GS
 * invocation owns a null Inventory receiver. Source array-null/index failures
 * have one actual IX.a(ILiz;)V frame. Error output is optional and disjoint.
 *
 * Owners remain live/exclusive. NULL and RAW Stacks are source-valid stores;
 * a checked native hold precedes replacing/releasing the old owning occurrence,
 * including self-alias stores. No allocation, changed flag, count clamp,
 * constructor-phase repair or Player/Container callback is introduced. Earlier
 * effects are preserved on failure. Server source dispatch remains separate. */
mc_inventory_status mc_inventory_player_source_set(mc_inventory_player *, int32_t slot,
                                                   mc_item_stack *value, mc_inventory_error *error);
mc_inventory_status mc_inventory_player_source_get(const mc_inventory_player *, int32_t slot,
                                                   const mc_item_stack **,
                                                   mc_inventory_error *error);
mc_inventory_status mc_inventory_player_source_cursor_get(const mc_inventory_player *,
                                                          const mc_item_stack **,
                                                          mc_inventory_error *);
/* Exact cursor field4 followed by fresh IX.d6 capture. The enclosing concrete
 * caller must invoke actual GS.b(Stack) at IX10 after a successful store. */
mc_inventory_status mc_inventory_player_source_cursor_store(mc_inventory_player *, mc_item_stack *,
                                                            mc_entity **notify_player,
                                                            mc_inventory_error *);

typedef struct mc_inventory_consume_error {
    mc_inventory_error cause;
    mc_inventory_site site;
    bool native_policy, source_entered, source_returned, found, count_stored, slot_cleared;
    int32_t slot, count_before, count_after;
    size_t searched;
} mc_inventory_consume_error;

/* Actual client IX.c(I)Z and its private f(I)I search. Scan the live main36
 * array in ascending order, ignoring selected/armor/count/damage. Decrement
 * the first matching ID with Java wrap, clearing its owning array occurrence
 * when the result is <=0. No changed flag, notification or statistic store.
 * NULL main array reaches f7; native owner/active/side refusals have no Source
 * frame. Keep the actual owner/arrays/Stacks live and exclusive; outputs are
 * disjoint. Error is optional and is a value, with no pending ownership. */
mc_inventory_status mc_inventory_player_consume(mc_inventory_player *, int32_t item_id, bool *out,
                                                mc_inventory_consume_error *);

#endif
