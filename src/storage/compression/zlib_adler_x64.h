#ifndef MC_STORAGE_COMPRESSION_ZLIB_ADLER_X64_H
#define MC_STORAGE_COMPRESSION_ZLIB_ADLER_X64_H

#if !defined(_M_ARM64EC) &&                                                                        \
    ((defined(_MSC_VER) && defined(_M_X64)) ||                                                     \
     (defined(__x86_64__) && defined(__SSE2__) && (defined(__GNUC__) || defined(__clang__))))
#define MC_ZLIB_ADLER_X64 1

#include <emmintrin.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { MC_ADLER_BASE = 65521, MC_ADLER_BLOCK = 2048 };

_Static_assert(MC_ADLER_BLOCK % 16 == 0 && MC_ADLER_BLOCK / 16 * 255 <= INT16_MAX,
               "byte-column totals fit the signed SSE2 dot product");

static inline uint32_t mc_adler_sum_words(__m128i values) {
    values = _mm_add_epi32(values, _mm_srli_si128(values, 8));
    values = _mm_add_epi32(values, _mm_srli_si128(values, 4));
    return (uint32_t)_mm_cvtsi128_si32(values);
}

static inline uint32_t mc_adler_sum_pairs(__m128i values) {
    return (uint32_t)_mm_cvtsi128_si32(_mm_add_epi64(values, _mm_srli_si128(values, 8)));
}

static inline size_t mc_adler_zero_prefix(const unsigned char *input, size_t count) {
    const __m128i zero = _mm_setzero_si128();
    size_t seen = 0;
    for (; count - seen >= 64; seen += 64) {
        __m128i a, b, c, d;
        memcpy(&a, input + seen, sizeof(a));
        memcpy(&b, input + seen + 16, sizeof(b));
        memcpy(&c, input + seen + 32, sizeof(c));
        memcpy(&d, input + seen + 48, sizeof(d));
        const __m128i bytes = _mm_or_si128(_mm_or_si128(a, b), _mm_or_si128(c, d));
        if (_mm_movemask_epi8(_mm_cmpeq_epi8(bytes, zero)) != 65535)
            break;
    }
    return seen;
}

static inline uint32_t mc_zlib_adler_x64(uint32_t s1, uint32_t s2, const unsigned char *input,
                                         size_t length) {
    const __m128i zero = _mm_setzero_si128();
    const __m128i weights_low = _mm_setr_epi16(16, 15, 14, 13, 12, 11, 10, 9);
    const __m128i weights_high = _mm_setr_epi16(8, 7, 6, 5, 4, 3, 2, 1);
    while (length >= 16) {
        size_t count = length < MC_ADLER_BLOCK ? length & ~(size_t)15 : MC_ADLER_BLOCK;
        if (count >= 128 && input[0] == 0 && input[63] == 0) {
            const uint32_t same = (uint32_t)mc_adler_zero_prefix(input, count);
            if (same != 0) {
                /* A zero byte leaves s1 unchanged and contributes it once to s2.
                 * The original block bound still applies before reduction. */
                s2 += s1 * same;
                input += same;
                length -= same;
                count -= same;
                if (count == 0) {
                    s2 %= MC_ADLER_BASE;
                    continue;
                }
            }
        }
        const unsigned char *end = input + count;
        __m128i sums = zero, prefixes = zero, columns_low = zero, columns_high = zero;
        do {
            __m128i bytes;
            memcpy(&bytes, input, sizeof(bytes));
            prefixes = _mm_add_epi64(prefixes, sums);
            sums = _mm_add_epi64(sums, _mm_sad_epu8(bytes, zero));
            columns_low = _mm_add_epi16(columns_low, _mm_unpacklo_epi8(bytes, zero));
            columns_high = _mm_add_epi16(columns_high, _mm_unpackhi_epi8(bytes, zero));
            input += 16;
        } while (input != end);

        /* Each previous vector contributes its sum to all 16 positions of the
         * next one. Each byte column has a fixed weight, so one dot product
         * after accumulation handles the weights within every vector. */
        const __m128i weighted = _mm_add_epi32(_mm_madd_epi16(columns_low, weights_low),
                                               _mm_madd_epi16(columns_high, weights_high));
        s2 = (s2 + s1 * (uint32_t)count + 16u * mc_adler_sum_pairs(prefixes) +
              mc_adler_sum_words(weighted)) %
             MC_ADLER_BASE;
        s1 = (s1 + mc_adler_sum_pairs(sums)) % MC_ADLER_BASE;
        length -= count;
    }
    if (length != 0) {
        do {
            s1 += *input++;
            s2 += s1;
        } while (--length != 0);
        s1 %= MC_ADLER_BASE;
        s2 %= MC_ADLER_BASE;
    }
    return (s2 << 16) | s1;
}

#endif
#endif
