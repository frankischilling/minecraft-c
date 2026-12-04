#include "mc/block/registry/runtime.h"

#include "registry_internal.h"
#include "runtime_internal.h"

#include <limits.h>
#include <stdint.h>

static mc_registry_status result(mc_registry_error *error, mc_registry_status status,
                                 const char *message) {
    if (error != NULL)
        *error = (mc_registry_error){.status = status,
                                     .message = message,
                                     .initializer_pc = -1,
                                     .block_id = -1,
                                     .constructor_class = NULL,
                                     .constructor_pc = -1,
                                     .profile_status = MC_JAVA_RANDOM_PROFILE_OK,
                                     .active_initializer_class = NULL,
                                     .active_initializer_pc = -1,
                                     .item_argument = -1};
    return status;
}

static mc_registry_status quiescent(const mc_registry_classes *classes, mc_registry_error *error) {
    if (classes == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "registry owner");
    if (classes->entered != 0)
        return result(error, MC_REGISTRY_BUSY, "registry initialization entered");
    return MC_REGISTRY_OK;
}

mc_registry_status mc_registry_bed_active_use(mc_registry_classes *classes,
                                              mc_registry_error *error) {
    if (classes == NULL || classes->options.side != MC_REGISTRY_CLIENT)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Bed actual client class owner");
    if (classes->entered == UINT_MAX)
        return result(error, MC_REGISTRY_LIMIT, "Bed initializer flow count");
    ++classes->entered;
    const mc_registry_status status = mc_registry_block_class_initialize(classes, MC_BLOCK_BED);
    --classes->entered;
    if (status != MC_REGISTRY_OK) {
        if (error != NULL)
            *error = classes->last_error;
        return status;
    }
    return result(error, MC_REGISTRY_OK, NULL);
}

mc_registry_status mc_registry_bed_table_get(mc_registry_classes *classes,
                                             mc_registry_bed_table_view *out,
                                             mc_registry_error *error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Bed table capture output");
    const mc_registry_status status = mc_registry_bed_active_use(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    *out = (mc_registry_bed_table_view){classes, classes->ve_a};
    return result(error, MC_REGISTRY_OK, NULL);
}

static mc_registry_status bed_array_failure(mc_registry_classes *classes, mc_registry_error *error,
                                            mc_registry_status status, const char *message) {
    (void)result(&classes->last_error, status, message);
    if (error != NULL)
        *error = classes->last_error;
    return status;
}

mc_registry_status mc_registry_bed_table_at(const mc_registry_bed_table_view *table, int32_t index,
                                            mc_registry_bed_row_view *out,
                                            mc_registry_error *error) {
    if (table == NULL || table->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Bed table element arguments");
    mc_registry_classes *classes = table->classes;
    if (table->identity == NULL)
        return bed_array_failure(classes, error, MC_REGISTRY_NULL_REFERENCE,
                                 "Bed captured outer array is null");
    size_t bytes;
    if (!mc_registry_permanent_extent(classes, table->identity, &bytes) ||
        bytes % sizeof(*table->identity) != 0)
        return bed_array_failure(classes, error, MC_REGISTRY_UNIMPLEMENTED_DEPENDENCY,
                                 "Bed captured outer array native owner");
    if (index < 0 || (size_t)index >= bytes / sizeof(*table->identity))
        return bed_array_failure(classes, error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                                 "Bed captured outer array index");
    *out = (mc_registry_bed_row_view){classes, table->identity[index]};
    return result(error, MC_REGISTRY_OK, NULL);
}

mc_registry_status mc_registry_bed_row_at(const mc_registry_bed_row_view *row, int32_t index,
                                          int32_t *out, mc_registry_error *error) {
    if (row == NULL || row->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Bed row element arguments");
    mc_registry_classes *classes = row->classes;
    if (row->identity == NULL)
        return bed_array_failure(classes, error, MC_REGISTRY_NULL_REFERENCE,
                                 "Bed captured row array is null");
    size_t bytes;
    if (!mc_registry_permanent_extent(classes, row->identity, &bytes) ||
        bytes % sizeof(int32_t) != 0)
        return bed_array_failure(classes, error, MC_REGISTRY_UNIMPLEMENTED_DEPENDENCY,
                                 "Bed captured row array native owner");
    if (index < 0 || (size_t)index >= bytes / sizeof(int32_t))
        return bed_array_failure(classes, error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                                 "Bed captured row array index");
    *out = row->identity[index];
    return result(error, MC_REGISTRY_OK, NULL);
}

mc_registry_status mc_registry_runtime_literal_ascii(mc_registry_classes *classes, const char *text,
                                                     const mc_registry_string **out,
                                                     mc_registry_error *error) {
    if (classes == NULL || text == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "runtime literal arguments");
    const mc_registry_string *literal = NULL;
    const mc_registry_status status = mc_registry_literal_ascii(classes, text, &literal);
    if (status != MC_REGISTRY_OK) {
        const char *message = classes->last_error.message;
        mc_registry_error cause;
        (void)result(&cause, status, message);
        classes->last_error = cause;
        if (error != NULL)
            *error = cause;
        return status;
    }
    *out = literal;
    return result(error, MC_REGISTRY_OK, NULL);
}

bool mc_registry_runtime_borrow_release(mc_registry_classes *classes) {
    if (classes == NULL || classes->runtime_borrows == 0)
        return false;
    --classes->runtime_borrows;
    return true;
}

mc_registry_status mc_registry_classes_retain(mc_registry_classes *classes,
                                              mc_registry_side expected_side,
                                              mc_java_random_profile *expected_profile,
                                              mc_registry_error *error) {
    mc_registry_status status = quiescent(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    if ((expected_side != MC_REGISTRY_CLIENT && expected_side != MC_REGISTRY_SERVER) ||
        expected_side != classes->options.side || expected_profile == NULL ||
        expected_profile != classes->options.random_profile)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "registry binding dependencies");
    if (classes->runtime_borrows == SIZE_MAX)
        return result(error, MC_REGISTRY_LIMIT, "registry binding count");
    ++classes->runtime_borrows;
    return result(error, MC_REGISTRY_OK, NULL);
}

mc_registry_status mc_registry_runtime_borrow_release_admit(const mc_registry_classes *classes,
                                                            mc_registry_error *error) {
    mc_registry_status status = quiescent(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    if (classes->runtime_borrows == 0)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "registry binding count is zero");
    return result(error, MC_REGISTRY_OK, NULL);
}

mc_registry_status mc_registry_classes_release(mc_registry_classes *classes,
                                               mc_registry_error *error) {
    const mc_registry_status status = mc_registry_runtime_borrow_release_admit(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    --classes->runtime_borrows;
    return status;
}

static mc_registry_status enter_blocks(mc_registry_classes *classes, mc_registry_error *error) {
    mc_registry_status status = quiescent(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    if (classes->blocks_phase == MC_REGISTRY_INITIALIZING)
        return result(error, MC_REGISTRY_BUSY, "registry initialization entered");
    ++classes->entered;
    return MC_REGISTRY_OK;
}

static mc_registry_status leave_blocks(mc_registry_classes *classes, mc_registry_status status,
                                       mc_registry_error *error) {
    --classes->entered;
    if (status != MC_REGISTRY_OK) {
        if (error != NULL)
            *error = classes->last_error;
        return status;
    }
    return result(error, MC_REGISTRY_OK, NULL);
}

static bool blocks_ready_idle(const mc_registry_classes *classes) {
    return classes != NULL && classes->entered == 0 && classes->blocks_phase == MC_REGISTRY_READY;
}

static bool ready_block_int_element(const int32_t *array, int32_t index, int32_t *out) {
    if (array == NULL || (uint32_t)index >= MC_REGISTRY_BLOCK_SLOTS)
        return false;
    *out = array[index];
    return true;
}

const int32_t *mc_registry_block_q_ready_array(const mc_registry_classes *classes) {
    return blocks_ready_idle(classes) ? classes->blocks.q : NULL;
}

bool mc_registry_block_q_read_ready(const mc_registry_classes *classes, int32_t index,
                                    int32_t *out) {
    return ready_block_int_element(mc_registry_block_q_ready_array(classes), index, out);
}

bool mc_registry_block_m_read_ready(const mc_registry_classes *classes, int32_t index,
                                    const mc_block **out) {
    if (!blocks_ready_idle(classes) || classes->blocks.m == NULL ||
        (uint32_t)index >= MC_REGISTRY_BLOCK_SLOTS)
        return false;
    *out = classes->blocks.m[index];
    return true;
}

bool mc_registry_block_n_read_ready(const mc_registry_classes *classes, int32_t index, bool *out) {
    if (!blocks_ready_idle(classes) || classes->blocks.n == NULL ||
        (uint32_t)index >= MC_REGISTRY_BLOCK_SLOTS)
        return false;
    *out = classes->blocks.n[index];
    return true;
}

bool mc_registry_block_s_read_ready(const mc_registry_classes *classes, int32_t index,
                                    int32_t *out) {
    return blocks_ready_idle(classes) && ready_block_int_element(classes->blocks.s, index, out);
}

static mc_registry_status block_static_get(mc_registry_classes *classes, const char *name,
                                           const mc_block **out, mc_registry_error *error,
                                           bool success_error) {
    if (name == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime static arguments");
    if (blocks_ready_idle(classes)) {
        size_t index;
        if (mc_registry_block_static_index(name, &index)) {
            /* Active use of a ready registry is synchronous and has no initializer work. */
            *out = classes->blocks.named[index];
            return result(success_error ? error : NULL, MC_REGISTRY_OK, NULL);
        }
    }
    mc_registry_status status = enter_blocks(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    mc_block *block = NULL;
    status = mc_registry_block_static_load(classes, name, &block);
    status =
        leave_blocks(classes, status, status == MC_REGISTRY_OK && !success_error ? NULL : error);
    if (status == MC_REGISTRY_OK)
        *out = block;
    return status;
}

mc_registry_status mc_registry_block_static_get(mc_registry_classes *classes, const char *name,
                                                const mc_block **out, mc_registry_error *error) {
    return block_static_get(classes, name, out, error, true);
}

mc_registry_status mc_registry_block_static_get_failure(mc_registry_classes *classes,
                                                        const char *name, const mc_block **out,
                                                        mc_registry_error *error) {
    return block_static_get(classes, name, out, error, false);
}

mc_registry_status mc_registry_block_get(mc_registry_classes *classes, int32_t id,
                                         const mc_block **out, mc_registry_error *error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime array output");
    mc_registry_status status = enter_blocks(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    const mc_block *block = NULL;
    status = mc_registry_blocks_active_use(classes);
    if (status == MC_REGISTRY_OK) {
        mc_block **array = classes->blocks.m;
        if (array == NULL)
            status = result(&classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                            "Block runtime m array is null");
        else if (id < 0 || id >= (int32_t)MC_REGISTRY_BLOCK_SLOTS)
            status = result(&classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                            "Block runtime m index");
        else
            block = array[id];
    }
    status = leave_blocks(classes, status, error);
    if (status == MC_REGISTRY_OK)
        *out = block;
    return status;
}

mc_registry_status mc_registry_block_opaque_get(mc_registry_classes *classes, int32_t id, bool *out,
                                                mc_registry_error *error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime opacity output");
    mc_registry_status status = enter_blocks(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    bool opaque = false;
    status = mc_registry_blocks_active_use(classes);
    if (status == MC_REGISTRY_OK) {
        const bool *array = classes->blocks.o;
        if (array == NULL)
            status = result(&classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                            "Block runtime o array is null");
        else if (id < 0 || id >= (int32_t)MC_REGISTRY_BLOCK_SLOTS)
            status = result(&classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                            "Block runtime o index");
        else
            opaque = array[id];
    }
    status = leave_blocks(classes, status, error);
    if (status == MC_REGISTRY_OK)
        *out = opaque;
    return status;
}

mc_registry_status mc_registry_material_get(mc_registry_classes *classes, mc_material_id id,
                                            mc_material **out, mc_registry_error *error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Material runtime output");
    mc_registry_status status = quiescent(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    if ((unsigned int)id >= (unsigned int)MC_MATERIAL_COUNT)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Material runtime selector");
    if (classes->options.materials == NULL)
        return result(error, MC_REGISTRY_NULL_REFERENCE, "Material runtime owner is null");
    mc_material *material = mc_materials_get(classes->options.materials, id);
    *out = material;
    return result(error, MC_REGISTRY_OK, NULL);
}

static mc_registry_status block_q_get(mc_registry_classes *classes, mc_registry_block_q_view *out,
                                      mc_registry_error *error, bool success_error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime q output");
    if (!blocks_ready_idle(classes)) {
        mc_registry_status status = enter_blocks(classes, error);
        if (status != MC_REGISTRY_OK)
            return status;
        status = mc_registry_blocks_active_use(classes);
        status = leave_blocks(classes, status, status == MC_REGISTRY_OK ? NULL : error);
        if (status != MC_REGISTRY_OK)
            return status;
    }
    const int32_t *identity = classes->blocks.q;
    *out = (mc_registry_block_q_view){classes, identity,
                                      identity == NULL ? 0u : MC_REGISTRY_BLOCK_SLOTS};
    return result(success_error ? error : NULL, MC_REGISTRY_OK, NULL);
}

static mc_registry_status block_q_at(const mc_registry_block_q_view *array, int32_t index,
                                     int32_t *out, mc_registry_error *error, bool success_error) {
    if (array == NULL || array->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime q element arguments");
    mc_registry_status status;
    if (array->identity == NULL) {
        status = result(&array->classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                        "Block runtime captured q array is null");
    } else {
        if (array->length > MC_REGISTRY_BLOCK_SLOTS)
            return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime q native extent");
        if (index < 0 || (size_t)index >= array->length) {
            status = result(&array->classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                            "Block runtime captured q index");
        } else {
            *out = array->identity[index];
            return result(success_error ? error : NULL, MC_REGISTRY_OK, NULL);
        }
    }
    if (error != NULL)
        *error = array->classes->last_error;
    return status;
}

mc_registry_status mc_registry_block_q_get(mc_registry_classes *classes,
                                           mc_registry_block_q_view *out,
                                           mc_registry_error *error) {
    return block_q_get(classes, out, error, true);
}

mc_registry_status mc_registry_block_q_at(const mc_registry_block_q_view *array, int32_t index,
                                          int32_t *out, mc_registry_error *error) {
    return block_q_at(array, index, out, error, true);
}

mc_registry_status mc_registry_block_q_get_failure(mc_registry_classes *classes,
                                                   mc_registry_block_q_view *out,
                                                   mc_registry_error *error) {
    return block_q_get(classes, out, error, false);
}

mc_registry_status mc_registry_block_q_at_failure(const mc_registry_block_q_view *array,
                                                  int32_t index, int32_t *out,
                                                  mc_registry_error *error) {
    return block_q_at(array, index, out, error, false);
}

static mc_registry_status block_m_get(mc_registry_classes *classes, mc_registry_block_m_view *out,
                                      mc_registry_error *error, bool success_error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime m output");
    if (!blocks_ready_idle(classes)) {
        mc_registry_status status = enter_blocks(classes, error);
        if (status != MC_REGISTRY_OK)
            return status;
        status = mc_registry_blocks_active_use(classes);
        status = leave_blocks(classes, status, status == MC_REGISTRY_OK ? NULL : error);
        if (status != MC_REGISTRY_OK)
            return status;
    }
    mc_block *const *identity = classes->blocks.m;
    *out = (mc_registry_block_m_view){classes, identity,
                                      identity == NULL ? 0u : MC_REGISTRY_BLOCK_SLOTS};
    return result(success_error ? error : NULL, MC_REGISTRY_OK, NULL);
}

static mc_registry_status block_m_at(const mc_registry_block_m_view *array, int32_t index,
                                     const mc_block **out, mc_registry_error *error,
                                     bool success_error) {
    if (array == NULL || array->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime m element arguments");
    mc_registry_status status;
    if (array->identity == NULL)
        status = result(&array->classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                        "Block runtime captured m array is null");
    else if (array->length > MC_REGISTRY_BLOCK_SLOTS)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime m native extent");
    else if (index < 0 || (size_t)index >= array->length)
        status = result(&array->classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                        "Block runtime captured m index");
    else {
        *out = array->identity[index];
        return result(success_error ? error : NULL, MC_REGISTRY_OK, NULL);
    }
    if (error != NULL)
        *error = array->classes->last_error;
    return status;
}

mc_registry_status mc_registry_block_m_get(mc_registry_classes *classes,
                                           mc_registry_block_m_view *out,
                                           mc_registry_error *error) {
    return block_m_get(classes, out, error, true);
}

mc_registry_status mc_registry_block_m_at(const mc_registry_block_m_view *array, int32_t index,
                                          const mc_block **out, mc_registry_error *error) {
    return block_m_at(array, index, out, error, true);
}

mc_registry_status mc_registry_block_m_get_failure(mc_registry_classes *classes,
                                                   mc_registry_block_m_view *out,
                                                   mc_registry_error *error) {
    return block_m_get(classes, out, error, false);
}

mc_registry_status mc_registry_block_m_at_failure(const mc_registry_block_m_view *array,
                                                  int32_t index, const mc_block **out,
                                                  mc_registry_error *error) {
    return block_m_at(array, index, out, error, false);
}

static mc_registry_status block_n_get(mc_registry_classes *classes, mc_registry_block_n_view *out,
                                      mc_registry_error *error, bool success_error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime n output");
    if (!blocks_ready_idle(classes)) {
        mc_registry_status status = enter_blocks(classes, error);
        if (status != MC_REGISTRY_OK)
            return status;
        status = mc_registry_blocks_active_use(classes);
        status = leave_blocks(classes, status, status == MC_REGISTRY_OK ? NULL : error);
        if (status != MC_REGISTRY_OK)
            return status;
    }
    const bool *identity = classes->blocks.n;
    (void)result(success_error ? error : NULL, MC_REGISTRY_OK, NULL);
    *out = (mc_registry_block_n_view){classes, identity,
                                      identity == NULL ? 0u : MC_REGISTRY_BLOCK_SLOTS};
    return MC_REGISTRY_OK;
}

static mc_registry_status block_n_at(const mc_registry_block_n_view *array, int32_t index,
                                     bool *out, mc_registry_error *error, bool success_error) {
    if (array == NULL || array->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime n element arguments");
    mc_registry_status status;
    if (array->identity == NULL)
        status = result(&array->classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                        "Block runtime captured n array is null");
    else if (array->length > MC_REGISTRY_BLOCK_SLOTS)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime n native extent");
    else if (index < 0 || (size_t)index >= array->length)
        status = result(&array->classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                        "Block runtime captured n index");
    else {
        *out = array->identity[index];
        return result(success_error ? error : NULL, MC_REGISTRY_OK, NULL);
    }
    if (error != NULL)
        *error = array->classes->last_error;
    return status;
}

mc_registry_status mc_registry_block_n_get(mc_registry_classes *classes,
                                           mc_registry_block_n_view *out,
                                           mc_registry_error *error) {
    return block_n_get(classes, out, error, true);
}

mc_registry_status mc_registry_block_n_at(const mc_registry_block_n_view *array, int32_t index,
                                          bool *out, mc_registry_error *error) {
    return block_n_at(array, index, out, error, true);
}

mc_registry_status mc_registry_block_n_get_failure(mc_registry_classes *classes,
                                                   mc_registry_block_n_view *out,
                                                   mc_registry_error *error) {
    return block_n_get(classes, out, error, false);
}

mc_registry_status mc_registry_block_n_at_failure(const mc_registry_block_n_view *array,
                                                  int32_t index, bool *out,
                                                  mc_registry_error *error) {
    return block_n_at(array, index, out, error, false);
}

mc_registry_status mc_registry_block_o_get(mc_registry_classes *classes,
                                           mc_registry_block_o_view *out,
                                           mc_registry_error *error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime o output");
    mc_registry_status status = enter_blocks(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    const bool *identity = NULL;
    status = mc_registry_blocks_active_use(classes);
    if (status == MC_REGISTRY_OK)
        identity = classes->blocks.o;
    status = leave_blocks(classes, status, error);
    if (status == MC_REGISTRY_OK)
        *out = (mc_registry_block_o_view){classes, identity,
                                          identity == NULL ? 0u : MC_REGISTRY_BLOCK_SLOTS};
    return status;
}

mc_registry_status mc_registry_block_o_at(const mc_registry_block_o_view *array, int32_t index,
                                          bool *out, mc_registry_error *error) {
    if (array == NULL || array->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime o element arguments");
    mc_registry_status status;
    if (array->identity == NULL)
        status = result(&array->classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                        "Block runtime captured o array is null");
    else if (array->length > MC_REGISTRY_BLOCK_SLOTS)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime o native extent");
    else if (index < 0 || (size_t)index >= array->length)
        status = result(&array->classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                        "Block runtime captured o index");
    else {
        *out = array->identity[index];
        return result(error, MC_REGISTRY_OK, NULL);
    }
    if (error != NULL)
        *error = array->classes->last_error;
    return status;
}

mc_registry_status mc_registry_block_p_get(mc_registry_classes *classes,
                                           mc_registry_block_p_view *out,
                                           mc_registry_error *error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime p output");
    mc_registry_status status = enter_blocks(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    const bool *identity = NULL;
    status = mc_registry_blocks_active_use(classes);
    if (status == MC_REGISTRY_OK)
        identity = classes->blocks.p;
    status = leave_blocks(classes, status, error);
    if (status == MC_REGISTRY_OK)
        *out = (mc_registry_block_p_view){classes, identity,
                                          identity == NULL ? 0u : MC_REGISTRY_BLOCK_SLOTS};
    return status;
}

mc_registry_status mc_registry_block_p_at(const mc_registry_block_p_view *array, int32_t index,
                                          bool *out, mc_registry_error *error) {
    if (array == NULL || array->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime p element arguments");
    mc_registry_status status;
    if (array->identity == NULL)
        status = result(&array->classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                        "Block runtime captured p array is null");
    else if (array->length > MC_REGISTRY_BLOCK_SLOTS)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime p native extent");
    else if (index < 0 || (size_t)index >= array->length)
        status = result(&array->classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                        "Block runtime captured p index");
    else {
        *out = array->identity[index];
        return result(error, MC_REGISTRY_OK, NULL);
    }
    if (error != NULL)
        *error = array->classes->last_error;
    return status;
}

mc_registry_status mc_registry_block_t_get(mc_registry_classes *classes,
                                           mc_registry_block_t_view *out,
                                           mc_registry_error *error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime t output");
    mc_registry_status status = enter_blocks(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    const bool *identity = NULL;
    status = mc_registry_blocks_active_use(classes);
    if (status == MC_REGISTRY_OK)
        identity = classes->blocks.t;
    status = leave_blocks(classes, status, error);
    if (status == MC_REGISTRY_OK)
        *out = (mc_registry_block_t_view){classes, identity,
                                          identity == NULL ? 0u : MC_REGISTRY_BLOCK_SLOTS};
    return status;
}

mc_registry_status mc_registry_block_t_at(const mc_registry_block_t_view *array, int32_t index,
                                          bool *out, mc_registry_error *error) {
    if (array == NULL || array->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime t element arguments");
    mc_registry_status status;
    if (array->identity == NULL)
        status = result(&array->classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                        "Block runtime captured t array is null");
    else if (array->length > MC_REGISTRY_BLOCK_SLOTS)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime t native extent");
    else if (index < 0 || (size_t)index >= array->length)
        status = result(&array->classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                        "Block runtime captured t index");
    else {
        *out = array->identity[index];
        return result(error, MC_REGISTRY_OK, NULL);
    }
    if (error != NULL)
        *error = array->classes->last_error;
    return status;
}

/* Actual captured Block.s emission array; same active-use/nullable rules as q. */
mc_registry_status mc_registry_block_s_get(mc_registry_classes *classes,
                                           mc_registry_block_s_view *out,
                                           mc_registry_error *error) {
    if (out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime s output");
    mc_registry_status status = enter_blocks(classes, error);
    if (status != MC_REGISTRY_OK)
        return status;
    const int32_t *identity = NULL;
    status = mc_registry_blocks_active_use(classes);
    if (status == MC_REGISTRY_OK)
        identity = classes->blocks.s;
    status = leave_blocks(classes, status, error);
    if (status == MC_REGISTRY_OK)
        *out =
            (mc_registry_block_s_view){.classes = classes,
                                       .identity = identity,
                                       .length = identity == NULL ? 0u : MC_REGISTRY_BLOCK_SLOTS};
    return status;
}

mc_registry_status mc_registry_block_s_at(const mc_registry_block_s_view *array, int32_t index,
                                          int32_t *out, mc_registry_error *error) {
    if (array == NULL || array->classes == NULL || out == NULL)
        return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime s element arguments");
    mc_registry_status status;
    if (array->identity == NULL) {
        status = result(&array->classes->last_error, MC_REGISTRY_NULL_REFERENCE,
                        "Block runtime captured s array is null");
    } else {
        if (array->length > MC_REGISTRY_BLOCK_SLOTS)
            return result(error, MC_REGISTRY_INVALID_ARGUMENT, "Block runtime s native extent");
        if (index < 0 || (size_t)index >= array->length) {
            status = result(&array->classes->last_error, MC_REGISTRY_INDEX_OUT_OF_RANGE,
                            "Block runtime captured s index");
        } else {
            *out = array->identity[index];
            return result(error, MC_REGISTRY_OK, NULL);
        }
    }
    if (error != NULL)
        *error = array->classes->last_error;
    return status;
}
