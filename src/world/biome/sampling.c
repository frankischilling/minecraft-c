#include "mc/world/biome/sampling.h"

#include "../../block/registry/registry_internal.h"
#include "biome_internal.h"
#include "sampling_internal.h"

#include <emmintrin.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct mc_biome_reference_array {
    mc_registry_classes *classes;
    size_t length;
    const mc_biome **elements;
    struct mc_biome_reference_array *next;
};

_Static_assert(sizeof(mc_biome_reference_array) % _Alignof(const mc_biome *) == 0,
               "reference array tail alignment");

static mc_registry_error native_error(mc_registry_status status, const char *message) {
    return (mc_registry_error){.status = status,
                               .message = message,
                               .initializer_pc = -1,
                               .block_id = -1,
                               .constructor_pc = -1,
                               .profile_status = MC_JAVA_RANDOM_PROFILE_OK,
                               .active_initializer_pc = -1,
                               .item_argument = -1};
}

static mc_registry_status finish(mc_biome_sampling_error *error, const mc_registry_error *registry,
                                 mc_biome_status climate_status, int32_t pc,
                                 const mc_biome_reference_array *array, size_t completed,
                                 size_t next_index) {
    if (error != NULL)
        *error = (mc_biome_sampling_error){.registry = *registry,
                                           .climate_status = climate_status,
                                           .sampler_pc = pc,
                                           .array = array,
                                           .cells_completed = completed,
                                           .next_index = next_index};
    return registry->status;
}

static bool owns_array(const mc_registry_classes *classes, const mc_biome_reference_array *array) {
    for (const mc_biome_reference_array *owned = classes->biomes.sample_arrays; owned != NULL;
         owned = owned->next)
        if (owned == array)
            return true;
    return false;
}

static mc_registry_status array_failure(mc_registry_classes *classes, mc_registry_status status,
                                        const char *message) {
    if (classes != NULL)
        classes->last_error = native_error(status, message);
    return status;
}

mc_registry_status mc_registry_biome_array_prepare(mc_registry_classes *classes,
                                                   mc_biome_reference_array *input, size_t length,
                                                   mc_biome_reference_array **out) {
    if (classes == NULL)
        return MC_REGISTRY_INVALID_ARGUMENT;
    if (classes->entered == 0 || out == NULL || (input != NULL && !owns_array(classes, input)))
        return array_failure(classes, MC_REGISTRY_INVALID_ARGUMENT,
                             "Biome reference array owner/output");
    if (length > INT32_MAX ||
        length > (SIZE_MAX - sizeof(mc_biome_reference_array)) / sizeof(const mc_biome *))
        return array_failure(classes, MC_REGISTRY_LIMIT, "Biome reference array native span");
    mc_biome_reference_array *array = input;
    if (array == NULL || array->length < length) {
        mc_biome_reference_array *replacement =
            mc_registry_allocate(classes, sizeof(*replacement) + length * sizeof(const mc_biome *));
        if (replacement == NULL) {
            /* Ordinary array allocation has no source initializer frame. */
            return array_failure(classes, classes->last_error.status, classes->last_error.message);
        }
        replacement->classes = classes;
        replacement->length = length;
        replacement->elements = (const mc_biome **)(replacement + 1);
        replacement->next = classes->biomes.sample_arrays;
        classes->biomes.sample_arrays = replacement;
        array = replacement;
    }
    *out = array;
    return MC_REGISTRY_OK;
}

mc_registry_status mc_registry_biome_array_fill(mc_registry_classes *classes,
                                                mc_biome_reference_array *array, size_t length,
                                                const mc_biome *value) {
    if (classes == NULL)
        return MC_REGISTRY_INVALID_ARGUMENT;
    if (classes->entered == 0)
        return array_failure(classes, MC_REGISTRY_INVALID_ARGUMENT,
                             "Biome reference fill requires an admitted flow");
    if (array == NULL)
        return array_failure(classes, MC_REGISTRY_NULL_REFERENCE, "Biome reference fill array");
    if (!owns_array(classes, array))
        return array_failure(classes, MC_REGISTRY_INVALID_ARGUMENT, "Biome reference fill owner");
    if (length > INT32_MAX)
        return array_failure(classes, MC_REGISTRY_LIMIT, "Biome reference fill native span");
    if (length > array->length)
        return array_failure(classes, MC_REGISTRY_INDEX_OUT_OF_RANGE, "Biome reference fill range");
    for (size_t i = 0; i < length; ++i)
        array->elements[i] = value;
    return MC_REGISTRY_OK;
}

static mc_registry_status climate_result(mc_biome_status status) {
    switch (status) {
        case MC_BIOME_OK:
            return MC_REGISTRY_OK;
        case MC_BIOME_LIMIT:
            return MC_REGISTRY_LIMIT;
        case MC_BIOME_ALLOCATION_FAILED:
            return MC_REGISTRY_ALLOCATION_FAILED;
        case MC_BIOME_INVALID_ARGUMENT:
        default:
            return MC_REGISTRY_INVALID_ARGUMENT;
    }
}

static bool reusable_channels(const mc_biome_manager *manager) {
    return manager->a.length != 0 && manager->b.length != 0 && manager->c.length != 0 &&
           manager->a.data != manager->b.data && manager->a.data != manager->c.data &&
           manager->b.data != manager->c.data;
}

static void replay_channel(mc_biome_double_buffer *channel, double value) {
    if (channel->length > 1)
        memset(channel->data + 1, 0, (channel->length - 1) * sizeof(double));
    channel->data[0] = value;
}

static mc_registry_status
sample_references(mc_registry_classes *classes, mc_biome_manager *manager, int32_t x, int32_t z,
                  size_t size, mc_biome_reference_array *input, mc_biome_reference_array **out,
                  mc_biome_sampling_error *error, mc_biome_point_replay *replay) {
    mc_registry_error cause = native_error(MC_REGISTRY_OK, NULL);
    if (classes == NULL || out == NULL) {
        cause = native_error(MC_REGISTRY_INVALID_ARGUMENT, "Biome sampler owner/output");
        return finish(error, &cause, MC_BIOME_OK, -1, NULL, 0, 0);
    }
    if (classes->entered != 0) {
        cause = native_error(MC_REGISTRY_BUSY, "Biome sampler registry entered");
        return finish(error, &cause, MC_BIOME_OK, -1, NULL, 0, 0);
    }
    if (!mc_biome_manager_sampling_valid(manager) ||
        (input != NULL && !owns_array(classes, input))) {
        cause = native_error(MC_REGISTRY_INVALID_ARGUMENT, "Biome sampler manager/input owner");
        return finish(error, &cause, MC_BIOME_INVALID_ARGUMENT, -1, NULL, 0, 0);
    }
    if (size > INT32_MAX || (size != 0 && size > (size_t)INT32_MAX / size)) {
        cause = native_error(MC_REGISTRY_LIMIT, "Biome sampler square extent");
        return finish(error, &cause, MC_BIOME_LIMIT, -1, NULL, 0, 0);
    }
    const size_t count = size * size;
    if (count > (SIZE_MAX - sizeof(mc_biome_reference_array)) / sizeof(const mc_biome *) ||
        count > SIZE_MAX / sizeof(double)) {
        cause = native_error(MC_REGISTRY_LIMIT, "Biome sampler native span");
        return finish(error, &cause, MC_BIOME_LIMIT, -1, NULL, 0, 0);
    }

    ++classes->entered;
    mc_biome_reference_array *array = input;
    int32_t pc = 19;
    size_t completed = 0, next_index = 0;
    mc_biome_status climate_status = MC_BIOME_OK;
    if (mc_registry_biome_array_prepare(classes, input, count, &array) != MC_REGISTRY_OK) {
        cause = classes->last_error;
        goto leave;
    }

    const unsigned int csr = replay == NULL ? 0u : _mm_getcsr();
    const bool remember = (csr & 0xffc0u) == 0x1f80u && reusable_channels(manager);
    /* A recorded status mask includes all sticky flags the raw fills raised.
     * Reuse only when those flags are already set, before mixing or lookup. */
    if (remember && replay->array == array && replay->x == x && replay->z == z &&
        (csr & replay->raised) == replay->raised) {
        replay_channel(&manager->a, replay->raw[0]);
        replay_channel(&manager->b, replay->raw[1]);
        replay_channel(&manager->c, replay->raw[2]);
    } else {
        pc = 49;
        climate_status =
            mc_biome_sample_channel_direct(manager, x, z, size, MC_BIOME_CONSTRUCT_TEMPERATURE);
        if (climate_status != MC_BIOME_OK)
            goto climate_failed;
        pc = 81;
        climate_status =
            mc_biome_sample_channel_direct(manager, x, z, size, MC_BIOME_CONSTRUCT_RAINFALL);
        if (climate_status != MC_BIOME_OK)
            goto climate_failed;
        pc = 113;
        climate_status =
            mc_biome_sample_channel_direct(manager, x, z, size, MC_BIOME_CONSTRUCT_AUXILIARY);
        if (climate_status != MC_BIOME_OK)
            goto climate_failed;
        if (remember) {
            *replay = (mc_biome_point_replay){
                .array = array,
                .raw = {manager->a.data[0], manager->b.data[0], manager->c.data[0]},
                .x = x,
                .z = z,
                .raised = _mm_getcsr() & 0x3fu};
        }
    }

    while (completed < count) {
        mc_biome_sample_process_cell(manager, completed);
        mc_biome_reference_array *target = array;
        const size_t target_index = next_index++;
        const double temperature = manager->a.data[completed];
        const double rainfall = manager->b.data[completed];
        const mc_biome *biome = NULL;
        pc = 314;
        const mc_registry_status status =
            mc_registry_biome_lookup(classes, temperature, rainfall, &biome);
        if (status != MC_REGISTRY_OK) {
            cause = classes->last_error;
            cause.status = status;
            goto leave;
        }
        target->elements[target_index] = biome;
        ++completed;
    }
    pc = 331;
    *out = array;
    goto leave;

climate_failed:
    cause = native_error(climate_result(climate_status), mc_biome_status_string(climate_status));
leave:
    --classes->entered;
    classes->last_error = cause;
    return finish(error, &cause, climate_status, pc, array, completed, next_index);
}

mc_registry_status mc_biome_sample_point_references(mc_registry_classes *classes,
                                                    mc_biome_manager *manager, int32_t x, int32_t z,
                                                    mc_biome_reference_array *input,
                                                    mc_biome_reference_array **out,
                                                    mc_biome_sampling_error *error,
                                                    mc_biome_point_replay *replay) {
    return sample_references(classes, manager, x, z, 1, input, out, error, replay);
}

mc_registry_status mc_biome_sample_references(mc_registry_classes *classes,
                                              mc_biome_manager *manager, int32_t x, int32_t z,
                                              size_t size, mc_biome_reference_array *input,
                                              mc_biome_reference_array **out,
                                              mc_biome_sampling_error *error) {
    return sample_references(classes, manager, x, z, size, input, out, error, NULL);
}

size_t mc_biome_reference_array_length(const mc_biome_reference_array *array) {
    return array == NULL ? 0 : array->length;
}

const mc_biome *const *mc_biome_reference_array_data(const mc_biome_reference_array *array) {
    return array == NULL ? NULL : array->elements;
}
