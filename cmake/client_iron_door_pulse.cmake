include_guard(GLOBAL)
option(MC_ENABLE_CLIENT_IRON_DOOR_PULSE_TESTS
    "Run local imported-resource Button-powered Iron Door pulse scene" OFF)

if(BUILD_TESTING AND TARGET mc_test_world_selection_loop)
    add_executable(mc_test_client_iron_door_pulse
        tests/client/gameplay/iron_door_pulse.c
        src/world/runtime/world_tick_random.c
        $<TARGET_OBJECTS:mc_test_world_scene_controls>)
    target_compile_definitions(mc_test_client_iron_door_pulse PRIVATE MC_WORLD_RANDOM_TICK_TEST_OBSERVER)
    target_include_directories(mc_test_client_iron_door_pulse PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}" src src/platform/time)
    target_link_libraries(mc_test_client_iron_door_pulse PRIVATE
        mc_client_runtime mc_client_saves mc_build_options)
    if(CMAKE_CXX_COMPILER_LOADED)
        set_property(TARGET mc_test_client_iron_door_pulse PROPERTY LINKER_LANGUAGE CXX)
    endif()
endif()

if(MC_ENABLE_CLIENT_IRON_DOOR_PULSE_TESTS)
    if((NOT WIN32 AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux") OR NOT BUILD_TESTING OR NOT TARGET mc_test_client_iron_door_pulse OR
       NOT MC_ENABLE_CLIENT_DISPLAY_TESTS OR NOT MC_APPLICATION_STARTUP_IMPORTED_RESOURCES)
        message(FATAL_ERROR "Iron Door pulse requires Windows or Linux client/display tests and imported resources")
    endif()
    add_test(NAME client.iron_door_pulse COMMAND Python3::Interpreter -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/client/test_iron_door_pulse.py"
        --executable "$<TARGET_FILE:mc_test_client_iron_door_pulse>"
        --assets "${MC_APPLICATION_STARTUP_IMPORTED_RESOURCES}"
        --work-dir "${CMAKE_CURRENT_BINARY_DIR}/iron-door-pulse-scenes")
    set_tests_properties(client.iron_door_pulse PROPERTIES
        LABELS "local;integration;client;input;graphics;storage"
        TIMEOUT 300)
    if(WIN32)
        set_tests_properties(client.iron_door_pulse PROPERTIES RESOURCE_LOCK mc_desktop_focus)
    endif()
endif()

if(BUILD_TESTING)
    foreach(mode IN ITEMS normal optimized)
        set(_mc_pulse_fixture_options -B)
        if(mode STREQUAL "optimized")
            list(APPEND _mc_pulse_fixture_options -O)
        endif()
        add_test(NAME "tools.iron_door_pulse_fixture_${mode}" COMMAND Python3::Interpreter
            ${_mc_pulse_fixture_options}
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/client/test_iron_door_pulse.py" --self-test)
        set_tests_properties("tools.iron_door_pulse_fixture_${mode}" PROPERTIES
            LABELS "public;unit;tools;client;storage" TIMEOUT 90)
    endforeach()
endif()
