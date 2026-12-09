#ifndef MC_CLIENT_DISPLAY_MATRIX_SOURCE_H
#define MC_CLIENT_DISPLAY_MATRIX_SOURCE_H
#include "display.h"

#include <string.h>

/* Exact existing rounded arithmetic; caller owns source state/order. */
static inline float mc_client_source_product(float left, float right) {
    volatile float rounded = left * right;
    return rounded;
}

static inline float mc_client_source_sum(float left, float right) {
    volatile float rounded = left + right;
    return rounded;
}

/* Keep the left payload when both inputs are NaNs. The arithmetic
 * preceding this selection still raises its normal exception flags. */
static inline float mc_client_source_matrix_nan(float left, float right, float rounded) {
    uint32_t left_bits, right_bits;
    memcpy(&left_bits, &left, sizeof(left_bits));
    memcpy(&right_bits, &right, sizeof(right_bits));
    if ((left_bits & UINT32_C(0x7fffffff)) > UINT32_C(0x7f800000) &&
        (right_bits & UINT32_C(0x7fffffff)) > UINT32_C(0x7f800000)) {
        left_bits |= UINT32_C(0x00400000);
        memcpy(&rounded, &left_bits, sizeof(rounded));
    }
    return rounded;
}

static inline float mc_client_source_matrix_product(float left, float right, bool ordered_nan) {
    const float rounded = mc_client_source_product(left, right);
    return ordered_nan ? mc_client_source_matrix_nan(left, right, rounded) : rounded;
}

static inline float mc_client_source_matrix_sum(float left, float right, bool ordered_nan) {
    const float rounded = mc_client_source_sum(left, right);
    return ordered_nan ? mc_client_source_matrix_nan(left, right, rounded) : rounded;
}

static inline void mc_client_source_translate_scalar(mc_client_modelview *matrix, float x, float y,
                                                     float z, bool ordered_nan) {
    for (size_t row = 0; row < 4; ++row) {
        const float px = mc_client_source_matrix_product(matrix->column_major[row], x, ordered_nan);
        const float py =
            mc_client_source_matrix_product(matrix->column_major[4 + row], y, ordered_nan);
        const float pz =
            mc_client_source_matrix_product(matrix->column_major[8 + row], z, ordered_nan);
        const float xy = mc_client_source_matrix_sum(px, py, ordered_nan);
        const float xyz = mc_client_source_matrix_sum(xy, pz, ordered_nan);
        matrix->column_major[12 + row] =
            mc_client_source_matrix_sum(xyz, matrix->column_major[12 + row], ordered_nan);
    }
}

static inline void mc_client_source_translate(mc_client_modelview *matrix, float x, float y,
                                              float z) {
    mc_client_source_translate_scalar(matrix, x, y, z, false);
}

#endif
