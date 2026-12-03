#ifndef MC_STORAGE_COMPRESSION_ZLIB_MATCH_X64_H
#define MC_STORAGE_COMPRESSION_ZLIB_MATCH_X64_H

#if !defined(FASTEST) && !defined(UNALIGNED_OK) && !defined(_M_ARM64EC) &&                         \
    (!defined(MAX_MATCH) || MAX_MATCH == 258) &&                                                   \
    ((defined(_MSC_VER) && defined(_M_X64)) ||                                                     \
     (defined(__x86_64__) && defined(__SSE2__) && (defined(__GNUC__) || defined(__clang__))))
#define MC_ZLIB_MATCH_X64 1

#include <emmintrin.h>
#include <stdint.h>
#include <string.h>
#if defined(_MSC_VER)
#include <intrin.h>
#endif

static inline uint32_t mc_zlib_match_word(const unsigned char *bytes) {
    uint32_t value;
    memcpy(&value, bytes, sizeof(value));
    return value;
}

/* Pinned zlib uses 16-bit indices and power-of-two table sizes of at least
 * 256. Subtraction clamps to NIL (zero) just like the scalar slide.
 * As in zlib's slide_hash, unused prev entries need not be initialized. */
#if defined(__has_feature)
#if __has_feature(memory_sanitizer)
__attribute__((no_sanitize("memory")))
#endif
#endif
static inline void
mc_zlib_slide_x64(unsigned short *positions, unsigned count, unsigned window_size) {
    const __m128i distance = _mm_set1_epi16((short)window_size);
    for (unsigned i = 0; i < count; i += 8) {
        __m128i indices;
        memcpy(&indices, positions + i, sizeof(indices));
        indices = _mm_subs_epu16(indices, distance);
        memcpy(positions + i, &indices, sizeof(indices));
    }
}

/* The zlib 1.3.2 caller has compared bytes 0 and 1. Both pointers have 258
 * readable bytes in the window. The final comparison ends at byte 257. */
static inline unsigned int mc_zlib_match_x64(const unsigned char *scan,
                                             const unsigned char *match) {
    for (unsigned int offset = 2; offset < 258; offset += 16) {
        __m128i left, right;
        memcpy(&left, scan + offset, sizeof(left));
        memcpy(&right, match + offset, sizeof(right));
        const unsigned int different =
            (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8(left, right)) ^ 0xffffu;
        if (different != 0) {
#if defined(_MSC_VER)
            unsigned long first;
            _BitScanForward(&first, different);
            return offset + (unsigned int)first;
#else
            return offset + (unsigned int)__builtin_ctz(different);
#endif
        }
    }
    return 258;
}

#endif
#endif
