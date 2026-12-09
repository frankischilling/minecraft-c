#ifndef MC_ITEM_USE_BOW_INTERNAL_H
#define MC_ITEM_USE_BOW_INTERNAL_H
#include "mc/item/use/use.h"

/* Actual entered QZ.a(Stack,World,Player)Stack, without the IZ wrapper's
 * initial Stack read. Nullable arguments are inspected only when reached;
 * even a NULL Stack may be the ordinary returned result. The same retained
 * call/child ownership and checked retirement contract as public Item use. */
mc_item_use_status mc_item_use_bow_begin(mc_registry_classes *, const mc_item *bow_receiver,
                                         mc_item_stack *, mc_world_runtime *, mc_entity *,
                                         const mc_item_use_context *, mc_item_use_call **,
                                         mc_item_use_error *);
#endif
