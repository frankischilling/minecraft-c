include_guard(GLOBAL)
if(NOT BUILD_TESTING)
    return()
endif()

add_executable(mc_test_iron_door_pulse tests/item/use/door/pulse.c)
target_include_directories(mc_test_iron_door_pulse PRIVATE src src/platform/time)
target_link_libraries(mc_test_iron_door_pulse PRIVATE mc_client_singleplayer_controller
    mc_resources mc_persistence mc_c_atomics mc_math_classes mc_build_options)
set(_iron_door_pulse_compare "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/world/iron_door_pulse/compare.py")
add_test(NAME world.iron_door_pulse COMMAND Python3::Interpreter -B "${_iron_door_pulse_compare}"
    --executable "$<TARGET_FILE:mc_test_iron_door_pulse>"
    --work-dir "${CMAKE_CURRENT_BINARY_DIR}/iron-door-pulse-reference")
set_tests_properties(world.iron_door_pulse PROPERTIES
    LABELS "public;integration;item;world;ownership" TIMEOUT 240)
foreach(_iron_door_pulse_mode IN ITEMS normal optimized)
    set(_iron_door_pulse_options -B)
    if(_iron_door_pulse_mode STREQUAL "optimized")
        list(APPEND _iron_door_pulse_options -O)
    endif()
    add_test(NAME "tools.iron_door_pulse_${_iron_door_pulse_mode}" COMMAND Python3::Interpreter ${_iron_door_pulse_options}
        "${_iron_door_pulse_compare}" --self-test)
    set_tests_properties("tools.iron_door_pulse_${_iron_door_pulse_mode}" PROPERTIES
        LABELS "public;unit;tools;world" TIMEOUT 90)
endforeach()
unset(_iron_door_pulse_compare)
unset(_iron_door_pulse_mode)
unset(_iron_door_pulse_options)
