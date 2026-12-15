#ifndef MC_WORLD_NOISE_SIMPLEX_INTERNAL_H
#define MC_WORLD_NOISE_SIMPLEX_INTERNAL_H

#include "mc/world/noise/simplex.h"

/* One point in a fixed Biome climate channel. The layers are initialized,
 * scale is positive and at most 0.25, frequency is in (0, 1], and output
 * holds at least one double. The whole output span is cleared. */
void mc_noise_simplex_fill_biome_point(const mc_noise_simplex *layers, size_t count, int32_t x,
                                       int32_t z, double scale, double frequency, double *output,
                                       size_t length);

#endif
