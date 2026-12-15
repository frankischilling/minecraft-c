# Keep the downloaded or offline source intact. This transformation applies
# only to the deflate.c from the pinned zlib 1.3.2 release.
set(_mc_zlib_deflate "${mc_zlib_SOURCE_DIR}/deflate.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_mc_zlib_deflate}")
file(READ "${_mc_zlib_deflate}" _mc_zlib_source)
string(REPLACE "\r\n" "\n" _mc_zlib_source "${_mc_zlib_source}")
string(SHA256 _mc_zlib_digest "${_mc_zlib_source}")
if(NOT _mc_zlib_digest STREQUAL "ea9ca4eb51b1a71aaf214b99f4a9fab177253d6268cae8e4c26d44d1812e52c2")
    return()
endif()

get_target_property(_mc_zlib_sources zlibstatic SOURCES)
list(FIND _mc_zlib_sources "deflate.c" _mc_zlib_index)
if(_mc_zlib_index EQUAL -1)
    return()
endif()

set(_mc_zlib_match_header "${CMAKE_CURRENT_LIST_DIR}/../src/storage/compression/zlib_match_x64.h")
string(REPLACE [=[#include "deflate.h"]=]
    "#include \"deflate.h\"\n\n/* Modified by Minecraft C to use SSE2 for match search and hash chains. */\n#include \"${_mc_zlib_match_header}\""
    _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[    Bytef *strend = s->window + s->strstart + MAX_MATCH;
]=] [=[#ifndef MC_ZLIB_MATCH_X64
    Bytef *strend = s->window + s->strstart + MAX_MATCH;
#endif
]=] _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[        scan += 2, match++;
]=] [=[#ifdef MC_ZLIB_MATCH_X64
        Assert(scan[2] == match[2], "match[2]?");
        len = (int)mc_zlib_match_x64(scan, match);
#else
        scan += 2, match++;
]=] _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[        scan = strend - MAX_MATCH;
]=] [=[        scan = strend - MAX_MATCH;
#endif
]=] _mc_zlib_source "${_mc_zlib_source}")

# Make the two-byte prefix check and the four-byte suffix check in native
# words. Every suffix byte must match before a candidate can beat best_len.
# At length 2 the suffix is the first three bytes.
string(REPLACE [=[    Byte scan_end1  = scan[best_len - 1];
    Byte scan_end   = scan[best_len];
]=] [=[#ifdef MC_ZLIB_MATCH_X64
    int filter_offset = best_len < 3 ? 0 : best_len - 3;
    uint32_t filter_mask = best_len < 3 ? UINT32_C(0x00ffffff) : UINT32_MAX;
    uint32_t scan_end = mc_zlib_match_word(scan + filter_offset) & filter_mask;
    uint16_t scan_start;
    memcpy(&scan_start, scan, sizeof(scan_start));
#else
    Byte scan_end1  = scan[best_len - 1];
    Byte scan_end   = scan[best_len];
#endif
]=] _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[        if (match[best_len]     != scan_end  ||
            match[best_len - 1] != scan_end1 ||
            *match              != *scan     ||
            *++match            != scan[1])      continue;
]=] [=[#ifdef MC_ZLIB_MATCH_X64
        uint16_t match_start;
        memcpy(&match_start, match, sizeof(match_start));
        if ((mc_zlib_match_word(match + filter_offset) & filter_mask) != scan_end ||
            match_start != scan_start) continue;
#else
        if (match[best_len]     != scan_end  ||
            match[best_len - 1] != scan_end1 ||
            *match              != *scan     ||
            *++match            != scan[1])      continue;
#endif
]=] _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[            scan_end1  = scan[best_len - 1];
            scan_end   = scan[best_len];
]=] [=[#ifdef MC_ZLIB_MATCH_X64
            filter_offset = best_len - 3;
            filter_mask = UINT32_MAX;
            scan_end = mc_zlib_match_word(scan + filter_offset);
#else
            scan_end1  = scan[best_len - 1];
            scan_end   = scan[best_len];
#endif
]=] _mc_zlib_source "${_mc_zlib_source}")

# Preserve zlib's original scalar slide for non-x64 builds.
string(REPLACE [=[local void slide_hash(deflate_state *s) {
]=] [=[local void slide_hash(deflate_state *s) {
#ifdef MC_ZLIB_MATCH_X64
    mc_zlib_slide_x64(s->head, s->hash_size, s->w_size);
    mc_zlib_slide_x64(s->prev, s->w_size, s->w_size);
#else
]=] _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[    s->slid = 1;
}
]=] [=[#endif
    s->slid = 1;
}
]=] _mc_zlib_source "${_mc_zlib_source}")

# Every complete three-byte string inside a constant-byte run has the same hash.
# Keep the distance-one shortcut and batch other runs inside an accepted
# match. The scalar insertions still handle strings that cross a run boundary.
string(REPLACE [=[            s->prev_length -= 2;
            do {
]=] [=[            s->prev_length -= 2;
#ifdef MC_ZLIB_MATCH_X64
            if (s->prev_length >= 16 && s->strstart - s->prev_match == 2) {
                const uInt count = s->prev_length - 2;
                Assert(s->strstart + count <= max_insert, "repeat lookahead");
                Assert(s->head[s->ins_h] == s->strstart, "repeat hash head");
                mc_zlib_repeat_links_x64(s->prev, s->strstart + 1, count, s->w_mask);
                s->strstart += count;
                s->head[s->ins_h] = (Pos)s->strstart;
                s->prev_length -= count;
            } else if (s->prev_length >= 16) {
                while (s->prev_length >= 16) {
                    const Bytef *bytes = s->window + s->strstart;
                    uInt length = 1;
                    /* A run of 17 bytes starting at any of the first 16
                     * positions includes both of these bytes. */
                    if (bytes[15] != bytes[16])
                        length = 16;
                    else if (mc_zlib_match_word(bytes) == (uint32_t)bytes[0] * UINT32_C(0x01010101))
                        length = mc_zlib_constant_prefix_x64(bytes, s->prev_length + 1);
                    if (length >= 17) {
                        const uInt count = length - 3;
                        Assert(s->strstart + count <= max_insert, "constant lookahead");
                        Assert(s->head[s->ins_h] == s->strstart, "constant hash head");
                        mc_zlib_repeat_links_x64(s->prev, s->strstart + 1, count, s->w_mask);
                        s->strstart += count;
                        s->head[s->ins_h] = (Pos)s->strstart;
                        s->prev_length -= count;
                        length -= count;
                    }
                    /* Insert remaining strings one at a time, reserving at
                     * least one position for the original loop below. */
                    do {
                        if (++s->strstart <= max_insert) {
                            INSERT_STRING(s, s->strstart, hash_head);
                        }
                        --s->prev_length;
                    } while (--length != 0 && s->prev_length > 1);
                }
            }
#endif
            do {
]=] _mc_zlib_source "${_mc_zlib_source}")

set(_mc_zlib_generated "${CMAKE_CURRENT_BINARY_DIR}/mc-zlib-native/deflate.c")
file(CONFIGURE OUTPUT "${_mc_zlib_generated}" CONTENT "${_mc_zlib_source}" @ONLY NEWLINE_STYLE UNIX)
list(REMOVE_AT _mc_zlib_sources ${_mc_zlib_index})
list(INSERT _mc_zlib_sources ${_mc_zlib_index} "${_mc_zlib_generated}")
set_property(TARGET zlibstatic PROPERTY SOURCES "${_mc_zlib_sources}")
