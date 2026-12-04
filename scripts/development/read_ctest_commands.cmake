cmake_minimum_required(VERSION 3.20)

# CTest's JSON listing can omit a command whose executable has not been
# built. Let CMake read its generated test files to recover those commands.
function(add_test)
    set(line "")
    math(EXPR last "${ARGC} - 1")
    foreach(index RANGE 0 "${last}")
        string(HEX "${ARGV${index}}" field)
        string(APPEND line "${field}\t")
    endforeach()
    file(APPEND "${MC_COMMANDS_FILE}" "${line}\n")
endfunction()

function(set_tests_properties)
    # CTest itself supplies the dependency and fixture properties.
endfunction()

function(subdirs)
    foreach(directory IN LISTS ARGN)
        set(testfile "${CMAKE_CURRENT_LIST_DIR}/${directory}/CTestTestfile.cmake")
        if(EXISTS "${testfile}")
            include("${testfile}")
        endif()
    endforeach()
endfunction()

file(WRITE "${MC_COMMANDS_FILE}" "")
include("${MC_BUILD_DIR}/CTestTestfile.cmake")
