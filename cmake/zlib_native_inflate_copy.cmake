# Keep the dependency source intact. Generate a replacement for the pinned
# inffast.c, and keep upstream code when another version is supplied.
set(_mc_zlib_inffast "${mc_zlib_SOURCE_DIR}/inffast.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_mc_zlib_inffast}")
file(READ "${_mc_zlib_inffast}" _mc_zlib_source)
string(REPLACE "\r\n" "\n" _mc_zlib_source "${_mc_zlib_source}")
string(SHA256 _mc_zlib_digest "${_mc_zlib_source}")
if(NOT _mc_zlib_digest STREQUAL "f96787a11bb7131ffd2221fb40db27f6a5a1dfb12f59c0bc388807010749c34a")
    return()
endif()

get_target_property(_mc_zlib_sources zlibstatic SOURCES)
list(FIND _mc_zlib_sources "inffast.c" _mc_zlib_index)
if(_mc_zlib_index EQUAL -1)
    return()
endif()

# This branch already has the match source in the current output buffer.
# Distance one repeats a single byte. A length no greater than the distance
# makes the two spans disjoint. Keep the byte loop for other overlapping runs.
string(REPLACE [=[                    from = out - dist;          /* copy direct from output */
                    do {                        /* minimum length is three */
]=] [=[#ifndef NO_MEMCPY
                    if (len >= 16) {
                        if (dist == 1) {
                            memset(out, out[-1], len);
                            out += len;
                            continue;
                        }
                        if (len <= dist) {
                            zmemcpy(out, out - dist, len);
                            out += len;
                            continue;
                        }
                    }
#endif
                    from = out - dist;          /* copy direct from output */
                    do {                        /* minimum length is three */
]=] _mc_zlib_source "${_mc_zlib_source}")

set(_mc_zlib_generated "${CMAKE_CURRENT_BINARY_DIR}/mc-zlib-native/inffast.c")
file(CONFIGURE OUTPUT "${_mc_zlib_generated}" CONTENT "${_mc_zlib_source}" @ONLY NEWLINE_STYLE UNIX)
list(REMOVE_AT _mc_zlib_sources ${_mc_zlib_index})
list(INSERT _mc_zlib_sources ${_mc_zlib_index} "${_mc_zlib_generated}")
set_property(TARGET zlibstatic PROPERTY SOURCES "${_mc_zlib_sources}")
