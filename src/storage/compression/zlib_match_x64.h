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

static inline void mc_zlib_repeat_range_x64(unsigned short *out, unsigned first, unsigned count) {
    const __m128i offsets = _mm_setr_epi16(0, 1, 2, 3, 4, 5, 6, 7);
    const __m128i stride = _mm_set1_epi16(8);
    __m128i previous = _mm_add_epi16(_mm_set1_epi16((short)first), offsets);
    unsigned i = 0;
    for (; i + 8 <= count; i += 8) {
        memcpy(out + i, &previous, sizeof(previous));
        previous = _mm_add_epi16(previous, stride);
    }
    if (i < count && count >= 8) {
        /* Repeat the preceding lanes with the same links to stay inside the range. */
        const unsigned tail = count - 8;
        const __m128i last = _mm_add_epi16(_mm_set1_epi16((short)(first + tail)), offsets);
        memcpy(out + tail, &last, sizeof(last));
        return;
    }
    for (; i < count; ++i)
        out[i] = (unsigned short)(first + i);
}

/* Each new position links to its immediately preceding window position.
 * Only the destination index wraps at the end of the prev table. */
static inline void mc_zlib_repeat_links_x64(unsigned short *prev, unsigned first, unsigned count,
                                            unsigned mask) {
    const unsigned offset = first & mask;
    const unsigned tail = mask + 1u - offset;
    if (count > tail) {
        mc_zlib_repeat_range_x64(prev + offset, first - 1u, tail);
        mc_zlib_repeat_range_x64(prev, first + tail - 1u, count - tail);
    } else {
        mc_zlib_repeat_range_x64(prev + offset, first - 1u, count);
    }
}

/* Scan no more than the bytes inside the accepted match. */
static inline unsigned mc_zlib_constant_prefix_x64(const unsigned char *bytes, unsigned length) {
    const __m128i repeated = _mm_set1_epi8((char)bytes[0]);
    unsigned offset = 0;
    for (; length - offset >= 16; offset += 16) {
        __m128i current;
        memcpy(&current, bytes + offset, sizeof(current));
        const unsigned int different =
            (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8(current, repeated)) ^ 0xffffu;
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
    while (offset < length && bytes[offset] == bytes[0])
        ++offset;
    return offset;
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
