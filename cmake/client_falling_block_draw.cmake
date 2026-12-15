include_guard(GLOBAL)
if(BUILD_TESTING AND TARGET mc_client_entity_renderer AND TARGET mc_client_application_startup AND TARGET mc_sound_backend)
    add_executable(mc_test_falling_block_draw tests/client/render/test_falling_block_draw.c)
    target_include_directories(mc_test_falling_block_draw PRIVATE src src/platform/time)
    target_link_libraries(mc_test_falling_block_draw PRIVATE
        mc_client_entity_renderer mc_simulation mc_math_classes mc_client_application_startup
        mc_sound_backend mc_client_assets mc_resources mc_c_atomics mc_build_options)
    if(WIN32)
        target_link_libraries(mc_test_falling_block_draw PRIVATE opengl32)
    else()
        find_package(OpenGL REQUIRED)
        target_link_libraries(mc_test_falling_block_draw PRIVATE OpenGL::GL)
    endif()
    if(CMAKE_CXX_COMPILER_LOADED)
        set_property(TARGET mc_test_falling_block_draw PROPERTY LINKER_LANGUAGE CXX)
    endif()
    if(MC_ENABLE_CLIENT_DISPLAY_TESTS)
        add_test(NAME client.falling_block_draw COMMAND Python3::Interpreter -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/client/test_falling_block_draw.py"
            --executable "$<TARGET_FILE:mc_test_falling_block_draw>"
            --work-dir "${CMAKE_CURRENT_BINARY_DIR}/falling-block-draw")
        set_tests_properties(client.falling_block_draw PROPERTIES
            LABELS "public;integration;client;world;graphics;ownership;replay" TIMEOUT 300)
    endif()
    foreach(_mc_falling_python IN ITEMS normal optimized)
        set(_mc_falling_flags -B)
        if(_mc_falling_python STREQUAL "optimized")
            list(APPEND _mc_falling_flags -O)
        endif()
        add_test(NAME "tools.falling_block_draw_${_mc_falling_python}" COMMAND Python3::Interpreter
            ${_mc_falling_flags} "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/client/test_falling_block_draw.py" --self-test)
        set_tests_properties("tools.falling_block_draw_${_mc_falling_python}" PROPERTIES
            LABELS "public;unit;tools;client;graphics" TIMEOUT 60)
    endforeach()
    unset(_mc_falling_python)
    unset(_mc_falling_flags)
endif()
