include_guard(GLOBAL)
option(MC_ENABLE_CLIENT_BOW_SHOT_TESTS
    "Run local imported-resource loaded Bow shot scene" OFF)

if(BUILD_TESTING AND TARGET mc_test_world_selection_loop)
    add_executable(mc_test_client_bow_shot
        tests/client/gameplay/test_bow_shot.c
        tests/client/world/test_load_world_foreign_loading.c
        tests/client/world/test_render_global_entities.c
        tests/client/world/test_refresh_entity.c
        tests/client/world/test_renderer_focus.c)
    target_include_directories(mc_test_client_bow_shot PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}" src src/platform/time)
    target_link_libraries(mc_test_client_bow_shot PRIVATE
        mc_client_runtime mc_client_saves mc_build_options)
    if(CMAKE_CXX_COMPILER_LOADED)
        set_property(TARGET mc_test_client_bow_shot PROPERTY LINKER_LANGUAGE CXX)
    endif()
endif()

if(MC_ENABLE_CLIENT_BOW_SHOT_TESTS)
    if(NOT WIN32 OR NOT BUILD_TESTING OR NOT TARGET mc_test_client_bow_shot OR
       NOT MC_ENABLE_CLIENT_DISPLAY_TESTS OR NOT MC_APPLICATION_STARTUP_IMPORTED_RESOURCES)
        message(FATAL_ERROR "Bow shot scene requires native Windows client/display tests and imported resources")
    endif()
    add_test(NAME client.bow_shot COMMAND Python3::Interpreter -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/client/test_bow_shot.py"
        --executable "$<TARGET_FILE:mc_test_client_bow_shot>"
        --assets "${MC_APPLICATION_STARTUP_IMPORTED_RESOURCES}"
        --work-dir "${CMAKE_CURRENT_BINARY_DIR}/bow-shot-scenes")
    set_tests_properties(client.bow_shot PROPERTIES
        LABELS "local;integration;client;input;graphics;entity;ownership;storage"
        RESOURCE_LOCK mc_desktop_focus TIMEOUT 600)
endif()

if(BUILD_TESTING)
    foreach(mode IN ITEMS normal optimized)
        set(_mc_bow_fixture_options -B)
        if(mode STREQUAL "optimized")
            list(APPEND _mc_bow_fixture_options -O)
        endif()
        add_test(NAME "tools.bow_shot_fixture_${mode}" COMMAND Python3::Interpreter
            ${_mc_bow_fixture_options}
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/client/test_bow_shot.py" --self-test)
        set_tests_properties("tools.bow_shot_fixture_${mode}" PROPERTIES
            LABELS "public;unit;tools;client;storage" TIMEOUT 90)
    endforeach()
endif()
