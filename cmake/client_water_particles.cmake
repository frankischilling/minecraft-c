target_sources(mc_simulation PRIVATE src/entity/particles/water.c)

if(BUILD_TESTING AND TARGET mc_client_render_global AND TARGET mc_sound_backend)
    add_executable(mc_test_water_particles tests/client/particles/test_water.c)
    target_include_directories(mc_test_water_particles PRIVATE src src/platform/time src/core/java)
    target_link_libraries(mc_test_water_particles PRIVATE mc_client_render_global
        mc_client_particles_draw mc_sound_backend mc_simulation mc_resources mc_persistence mc_c_atomics
        mc_math_classes mc_build_options)
    if(CMAKE_CXX_COMPILER_LOADED)
        set_property(TARGET mc_test_water_particles PROPERTY LINKER_LANGUAGE CXX)
    endif()
    add_test(NAME client.water_particles COMMAND Python3::Interpreter -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/entity/water_particles/compare.py"
        "$<TARGET_FILE:mc_test_water_particles>")
    set_tests_properties(client.water_particles PROPERTIES
        LABELS "public;integration;client;entity;world" TIMEOUT 90)
endif()
