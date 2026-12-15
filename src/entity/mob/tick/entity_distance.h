#ifndef MC_ENTITY_MOB_TICK_ENTITY_DISTANCE_H
#define MC_ENTITY_MOB_TICK_ENTITY_DISTANCE_H
#include "../../entity_internal.h"
#include "../../player/tick_math_internal.h"

/* SN.f(Entity) narrows each subtraction before its float squares and sums.
 * IN.c widens the rounded sum for Math.sqrt, then returns a float. */
static inline float mt_entity_distance(const mc_entity *receiver, const mc_entity *other) {
    const float x = at_narrow(at_sub(receiver->base.x, other->base.x));
    const float y = at_narrow(at_sub(receiver->base.y, other->base.y));
    const float z = at_narrow(at_sub(receiver->base.z, other->base.z));
    return at_root(at_widen(at_fadd(at_fadd(at_fmul(x, x), at_fmul(y, y)), at_fmul(z, z))));
}
#endif
