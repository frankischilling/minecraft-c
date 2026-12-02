include_guard(GLOBAL)

if(TARGET mc_simulation)
    target_sources(mc_simulation PRIVATE src/entity/falling_sand/tick.c)
    if(BUILD_TESTING)
        add_executable(mc_test_falling_tick_reference tests/entity/falling_sand/reference.c)
        target_include_directories(mc_test_falling_tick_reference PRIVATE src src/core/java)
        target_link_libraries(mc_test_falling_tick_reference PRIVATE
            mc_simulation mc_resources mc_persistence mc_c_atomics mc_math_classes mc_build_options)
        add_test(NAME entity.falling_tick_reference COMMAND Python3::Interpreter -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/entity/falling_tick/compare.py"
            --executable "$<TARGET_FILE:mc_test_falling_tick_reference>"
            --work-dir "${CMAKE_CURRENT_BINARY_DIR}/falling-tick-reference")
        set_tests_properties(entity.falling_tick_reference PROPERTIES
            LABELS "public;integration;entity;world;ownership;math;reference;replay" TIMEOUT 240)
        foreach(mode IN ITEMS normal optimized)
            set(_mc_falling_tick_options -B)
            if(mode STREQUAL "optimized")
                list(APPEND _mc_falling_tick_options -O)
            endif()
            add_test(NAME "tools.falling_tick_reference_${mode}" COMMAND Python3::Interpreter
                ${_mc_falling_tick_options}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/entity/falling_tick/compare.py" --self-test)
            set_tests_properties("tools.falling_tick_reference_${mode}" PROPERTIES
                LABELS "public;unit;tools;entity;reference" TIMEOUT 90)
        endforeach()
        unset(_mc_falling_tick_options)
        add_executable(mc_test_falling_tick tests/entity/falling_sand/test_tick.c)
        target_include_directories(mc_test_falling_tick PRIVATE src)
        target_link_libraries(mc_test_falling_tick PRIVATE
            mc_simulation mc_c_atomics mc_build_options)
        add_test(NAME entity.falling_tick COMMAND Python3::Interpreter -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/entity/test_falling_tick.py"
            --executable "$<TARGET_FILE:mc_test_falling_tick>"
            --work-dir "${CMAKE_CURRENT_BINARY_DIR}/falling-tick-contracts")
        set_tests_properties(entity.falling_tick PROPERTIES
            LABELS "public;integration;entity;world;ownership;math" TIMEOUT 180)
    endif()
endif()
