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
    "#include \"deflate.h\"\n\n/* Modified by Minecraft C to use SSE2 for the bounded match comparison. */\n#include \"${_mc_zlib_match_header}\""
    _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[    Bytef *strend = s->window + s->strstart + MAX_MATCH;
]=] [=[#ifndef MC_ZLIB_MATCH_X64
    Bytef *strend = s->window + s->strstart + MAX_MATCH;
#endif
]=] _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[        scan += 2, match++;
]=] [=[#ifdef MC_ZLIB_MATCH_X64
        Assert(scan[2] == match[1], "match[2]?");
        len = (int)mc_zlib_match_x64(scan, match - 1);
#else
        scan += 2, match++;
]=] _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[        scan = strend - MAX_MATCH;
]=] [=[        scan = strend - MAX_MATCH;
#endif
]=] _mc_zlib_source "${_mc_zlib_source}")

set(_mc_zlib_generated "${CMAKE_CURRENT_BINARY_DIR}/mc-zlib-native/deflate.c")
file(CONFIGURE OUTPUT "${_mc_zlib_generated}" CONTENT "${_mc_zlib_source}" @ONLY NEWLINE_STYLE UNIX)
list(REMOVE_AT _mc_zlib_sources ${_mc_zlib_index})
list(INSERT _mc_zlib_sources ${_mc_zlib_index} "${_mc_zlib_generated}")
set_property(TARGET zlibstatic PROPERTY SOURCES "${_mc_zlib_sources}")
