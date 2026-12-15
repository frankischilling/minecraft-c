#ifndef MC_ITEM_USE_DOOR_INTERNAL_H
#define MC_ITEM_USE_DOOR_INTERNAL_H

#include "mc/item/use/use.h"

/* Actual entered HU.a, sharing the ordinary IZ implementation. Nullable source
 * arguments are inspected only when reached; this entry has no IZ statistic
 * tail. The returned call owns the same complete prefix through retirement. */
mc_item_use_status mc_item_use_door_begin(mc_registry_classes *, const mc_item *receiver,
                                          mc_item_stack *, mc_entity *, mc_world_runtime *,
                                          int32_t x, int32_t y, int32_t z, int32_t face,
                                          const mc_item_use_context *, mc_item_use_call **,
                                          mc_item_use_error *);

#endif
