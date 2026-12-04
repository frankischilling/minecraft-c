# Leave the dependency source intact and patch only the pinned Adler-32 source.
set(_mc_zlib_adler "${mc_zlib_SOURCE_DIR}/adler32.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_mc_zlib_adler}")
file(READ "${_mc_zlib_adler}" _mc_zlib_source)
string(REPLACE "\r\n" "\n" _mc_zlib_source "${_mc_zlib_source}")
string(SHA256 _mc_zlib_digest "${_mc_zlib_source}")
if(NOT _mc_zlib_digest STREQUAL "9cd1443a24ff2a3053961695bd432035c58347386a420d3388232376ebabe211")
    return()
endif()

get_target_property(_mc_zlib_sources zlibstatic SOURCES)
list(FIND _mc_zlib_sources "adler32.c" _mc_zlib_index)
if(_mc_zlib_index EQUAL -1)
    return()
endif()

set(_mc_zlib_adler_header "${CMAKE_CURRENT_LIST_DIR}/../src/storage/compression/zlib_adler_x64.h")
string(REPLACE [=[#include "zutil.h"]=]
    "#include \"zutil.h\"\n\n/* Modified by Minecraft C to use SSE2 for Adler-32. */\n#include \"${_mc_zlib_adler_header}\""
    _mc_zlib_source "${_mc_zlib_source}")
string(REPLACE [=[    /* do length NMAX blocks -- requires just one modulo operation */]=]
    [=[#ifdef MC_ZLIB_ADLER_X64
    /* A noncanonical initial state follows the upstream scalar rules. */
    if (len >= 64 && adler < BASE && sum2 < BASE) {
        return mc_zlib_adler_x64((uint32_t)adler, (uint32_t)sum2, buf, len);
    }
#endif

    /* do length NMAX blocks -- requires just one modulo operation */]=]
    _mc_zlib_source "${_mc_zlib_source}")

set(_mc_zlib_generated "${CMAKE_CURRENT_BINARY_DIR}/mc-zlib-native/adler32.c")
file(CONFIGURE OUTPUT "${_mc_zlib_generated}" CONTENT "${_mc_zlib_source}" @ONLY NEWLINE_STYLE UNIX)
list(REMOVE_AT _mc_zlib_sources ${_mc_zlib_index})
list(INSERT _mc_zlib_sources ${_mc_zlib_index} "${_mc_zlib_generated}")
set_property(TARGET zlibstatic PROPERTY SOURCES "${_mc_zlib_sources}")
