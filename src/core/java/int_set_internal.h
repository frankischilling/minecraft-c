#ifndef MC_CORE_JAVA_INT_SET_INTERNAL_H
#define MC_CORE_JAVA_INT_SET_INTERNAL_H

#include "mc/core/java/int_set.h"

struct mc_java_hash_node;

struct mc_java_int_set {
    mc_java_int_set_limits limits;
    mc_java_int_set_allocator allocator;
    struct mc_java_hash_node **buckets;
    size_t size;
    uint32_t capacity, threshold;
};

static inline size_t mc_java_int_set_size_internal(const mc_java_int_set *set) {
    return set == NULL ? 0 : set->size;
}

#endif
