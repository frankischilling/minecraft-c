#ifndef MC_CORE_TEXT_MUTF8_OUTPUT_H
#define MC_CORE_TEXT_MUTF8_OUTPUT_H

#include "mc/core/text/mutf8.h"

/* The caller has measured this immutable input and validated that the
 * disjoint output has space for the full payload. Returns the byte count. */
size_t mc_mutf8_encode_measured(const uint16_t *input, size_t units, uint8_t *output);

#endif
