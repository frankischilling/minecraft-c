include_guard(GLOBAL)
option(MC_ENABLE_CLIENT_DOOR_PLACEMENT_TESTS
    "Run local imported-resource loaded Door placement scenes" OFF)

if(BUILD_TESTING AND TARGET mc_client_render_global AND TARGET mc_client_entity_renderer)
    add_executable(mc_test_door_geometry tests/client/gameplay/door_geometry.c)
    target_include_directories(mc_test_door_geometry PRIVATE src src/platform/time)
    target_link_libraries(mc_test_door_geometry PRIVATE
        mc_client_entity_renderer mc_client_render_global mc_client_singleplayer_controller
        mc_simulation mc_resources mc_math_classes mc_c_atomics mc_build_options)
    if(CMAKE_CXX_COMPILER_LOADED)
        set_property(TARGET mc_test_door_geometry PROPERTY LINKER_LANGUAGE CXX)
    endif()
    add_test(NAME client.door_geometry COMMAND Python3::Interpreter -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/client/door_geometry/run_native.py"
        --executable "$<TARGET_FILE:mc_test_door_geometry>"
        --work-dir "${CMAKE_CURRENT_BINARY_DIR}/door-geometry-controls")
    set_tests_properties(client.door_geometry PROPERTIES
        LABELS "public;integration;client;world;graphics;ownership;reference;replay" TIMEOUT 180)
endif()

if(BUILD_TESTING AND TARGET mc_test_world_selection_loop)
    add_executable(mc_test_client_door_placement
        tests/client/gameplay/door_placement.c
        tests/client/world/test_load_world_foreign_loading.c
        tests/client/world/test_render_global_entities.c
        tests/client/world/test_refresh_entity.c
        tests/client/world/test_renderer_focus.c)
    target_include_directories(mc_test_client_door_placement PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}" src src/platform/time)
    target_link_libraries(mc_test_client_door_placement PRIVATE
        mc_client_runtime mc_client_saves mc_build_options)
    if(CMAKE_CXX_COMPILER_LOADED)
        set_property(TARGET mc_test_client_door_placement PROPERTY LINKER_LANGUAGE CXX)
    endif()
endif()

if(MC_ENABLE_CLIENT_DOOR_PLACEMENT_TESTS)
    if(NOT WIN32 OR NOT BUILD_TESTING OR NOT TARGET mc_test_client_door_placement OR
       NOT MC_ENABLE_CLIENT_DISPLAY_TESTS OR NOT MC_APPLICATION_STARTUP_IMPORTED_RESOURCES)
        message(FATAL_ERROR "Door placement scenes require native Windows client/display tests and imported resources")
    endif()
    add_test(NAME client.door_placement COMMAND Python3::Interpreter -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/client/test_door_placement.py"
        --executable "$<TARGET_FILE:mc_test_client_door_placement>"
        --assets "${MC_APPLICATION_STARTUP_IMPORTED_RESOURCES}"
        --work-dir "${CMAKE_CURRENT_BINARY_DIR}/door-placement-scenes")
    set_tests_properties(client.door_placement PROPERTIES
        LABELS "local;integration;client;input;graphics;storage"
        RESOURCE_LOCK mc_desktop_focus TIMEOUT 900)
endif()

if(BUILD_TESTING)
    foreach(mode IN ITEMS normal optimized)
        set(_mc_door_fixture_options -B)
        if(mode STREQUAL "optimized")
            list(APPEND _mc_door_fixture_options -O)
        endif()
        add_test(NAME "tools.door_placement_fixture_${mode}" COMMAND Python3::Interpreter
            ${_mc_door_fixture_options}
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/client/test_door_placement.py" --self-test)
        set_tests_properties("tools.door_placement_fixture_${mode}" PROPERTIES
            LABELS "public;unit;tools;client;storage" TIMEOUT 90)
    endforeach()
endif()
