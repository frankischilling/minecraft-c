if(BUILD_TESTING AND TARGET mc_simulation)
    add_executable(mc_test_source_world_saving tests/world/runtime/saving/test_source_saving.c)
    target_include_directories(mc_test_source_world_saving PRIVATE src)
    target_link_libraries(mc_test_source_world_saving PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    add_test(NAME world.source_saving COMMAND Python3::Interpreter -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/world/test_source_saving.py"
        --executable "$<TARGET_FILE:mc_test_source_world_saving>"
        --source-root "${CMAKE_CURRENT_SOURCE_DIR}"
        --work-dir "${CMAKE_CURRENT_BINARY_DIR}/source-world-saving-controls")
    set_tests_properties(world.source_saving PROPERTIES
        LABELS "public;integration;world;storage;ownership;filesystem" TIMEOUT 600)
endif()

if(BUILD_TESTING AND TARGET mc_simulation)
    add_executable(mc_test_source_owned_cache tests/world/runtime/saving/test_owned_cache.c)
    target_include_directories(mc_test_source_owned_cache PRIVATE src)
    target_link_libraries(mc_test_source_owned_cache PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    add_test(NAME world.source_owned_cache COMMAND Python3::Interpreter -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/world/test_owned_cache.py"
        --executable "$<TARGET_FILE:mc_test_source_owned_cache>"
        --source-root "${CMAKE_CURRENT_SOURCE_DIR}"
        --work-dir "${CMAKE_CURRENT_BINARY_DIR}/source-owned-cache-controls")
    set_tests_properties(world.source_owned_cache PROPERTIES
        LABELS "public;integration;world;storage;ownership;filesystem" TIMEOUT 300)

    add_executable(mc_test_source_stage_progress tests/world/runtime/saving/test_stage_progress.c)
    target_include_directories(mc_test_source_stage_progress PRIVATE src)
    target_link_libraries(mc_test_source_stage_progress PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    add_test(NAME world.source_stage_progress COMMAND Python3::Interpreter -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/world/test_stage_progress.py"
        --executable "$<TARGET_FILE:mc_test_source_stage_progress>"
        --source-root "${CMAKE_CURRENT_SOURCE_DIR}"
        --work-dir "${CMAKE_CURRENT_BINARY_DIR}/source-stage-progress-controls")
    set_tests_properties(world.source_stage_progress PROPERTIES
        LABELS "public;integration;world;storage;ownership;filesystem" TIMEOUT 300)
    add_test(NAME tools.source_stage_progress_controller COMMAND Python3::Interpreter -B -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/world" -p test_stage_progress_driver.py)
    set_tests_properties(tools.source_stage_progress_controller PROPERTIES
        LABELS "public;unit;tools;world;storage" TIMEOUT 30)
endif()

option(MC_BUILD_BENCHMARKS "Build optional fixed-work benchmarks" OFF)
if(BUILD_TESTING AND TARGET mc_world)
    add_executable(mc_test_cache_validation_controls tests/benchmarks/cache_validation.c)
    target_link_libraries(mc_test_cache_validation_controls PRIVATE mc_world mc_build_options)
    add_test(NAME world.cache_validation_controls COMMAND mc_test_cache_validation_controls controls)
    set_tests_properties(world.cache_validation_controls PROPERTIES
        LABELS "public;unit;world;ownership" TIMEOUT 60)
endif()
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    foreach(_mc_scope_python_mode IN ITEMS normal optimized)
        set(_mc_scope_python_flags -B)
        if(_mc_scope_python_mode STREQUAL "optimized")
            list(APPEND _mc_scope_python_flags -O)
        endif()
        add_test(NAME "tools.provider_cache_scope_${_mc_scope_python_mode}"
            COMMAND Python3::Interpreter ${_mc_scope_python_flags} -m unittest discover
            -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/benchmarks"
            -p test_provider_cache_scope.py)
        set_tests_properties("tools.provider_cache_scope_${_mc_scope_python_mode}" PROPERTIES
            LABELS "public;unit;tools;world;performance" TIMEOUT 30)
    endforeach()
    unset(_mc_scope_python_flags)
    unset(_mc_scope_python_mode)
    foreach(_mc_quiet_python_mode IN ITEMS normal optimized)
        set(_mc_quiet_python_flags -B)
        if(_mc_quiet_python_mode STREQUAL "optimized")
            list(APPEND _mc_quiet_python_flags -O)
        endif()
        add_test(NAME "tools.quiet_setter_noop_${_mc_quiet_python_mode}"
            COMMAND Python3::Interpreter ${_mc_quiet_python_flags} -m unittest discover
            -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/benchmarks"
            -p test_quiet_setter_noop.py)
        set_tests_properties("tools.quiet_setter_noop_${_mc_quiet_python_mode}" PROPERTIES
            LABELS "public;unit;tools;world;performance" TIMEOUT 30)
    endforeach()
    unset(_mc_quiet_python_flags)
    unset(_mc_quiet_python_mode)
    add_test(NAME tools.client_frame_observations COMMAND Python3::Interpreter -B -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/benchmarks" -p test_client_frames_run.py)
    set_tests_properties(tools.client_frame_observations PROPERTIES
        LABELS "public;unit;tools;client;performance" TIMEOUT 30)
    add_test(NAME tools.world_random_tick_observations COMMAND Python3::Interpreter -B -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/benchmarks" -p test_world_random_tick.py)
    set_tests_properties(tools.world_random_tick_observations PROPERTIES
        LABELS "public;unit;tools;world;performance" TIMEOUT 30)
    add_test(NAME tools.far_terrain_frame_receipt COMMAND Python3::Interpreter -B -O
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/benchmarks/far_frame_attribution/verify_receipt.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/benchmarks/far_frame_attribution/far-attribution.json")
    set_tests_properties(tools.far_terrain_frame_receipt PROPERTIES
        LABELS "public;unit;tools;client;performance" TIMEOUT 30)
    add_test(NAME tools.chunk_cache_render_benchmarks COMMAND Python3::Interpreter -B -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/benchmarks" -p test_chunk_cache_render.py)
    set_tests_properties(tools.chunk_cache_render_benchmarks PROPERTIES
        LABELS "public;unit;tools;world;performance" TIMEOUT 30)
    add_test(NAME tools.random_blocks_benchmarks COMMAND Python3::Interpreter -B -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/benchmarks" -p test_random_blocks.py)
    set_tests_properties(tools.random_blocks_benchmarks PROPERTIES
        LABELS "public;unit;tools;world;performance" TIMEOUT 30)
    add_test(NAME tools.static_cpu_benchmarks COMMAND Python3::Interpreter -B -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/world" -p test_static_cpu_benchmarks.py)
    set_tests_properties(tools.static_cpu_benchmarks PROPERTIES
        LABELS "public;unit;tools;world;performance" TIMEOUT 30)
endif()
if(MC_BUILD_BENCHMARKS AND BUILD_TESTING AND TARGET mc_simulation)
    add_library(mc_benchmark_random_display_workload OBJECT tests/benchmarks/random_display.c)
    target_include_directories(mc_benchmark_random_display_workload PRIVATE src src/core/java)
    target_link_libraries(mc_benchmark_random_display_workload PRIVATE
        mc_simulation mc_resources mc_c_atomics mc_math_classes mc_build_options)
    foreach(_mc_random_display_adapter IN ITEMS detailed failure)
        add_executable("mc_benchmark_random_display_${_mc_random_display_adapter}"
            "tests/benchmarks/random_display_${_mc_random_display_adapter}.c"
            $<TARGET_OBJECTS:mc_benchmark_random_display_workload>)
        target_include_directories("mc_benchmark_random_display_${_mc_random_display_adapter}"
            PRIVATE src src/core/java)
        target_link_libraries("mc_benchmark_random_display_${_mc_random_display_adapter}" PRIVATE
            mc_simulation mc_resources mc_c_atomics mc_math_classes mc_build_options)
        set_target_properties("mc_benchmark_random_display_${_mc_random_display_adapter}"
            PROPERTIES MC_NO_SHELL32_DELAYLOAD TRUE)
    endforeach()
    unset(_mc_random_display_adapter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME world.random_display_benchmark_controls COMMAND Python3::Interpreter -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/world/benchmark_random_display.py"
            --executable "detailed=$<TARGET_FILE:mc_benchmark_random_display_detailed>"
            --executable "failure=$<TARGET_FILE:mc_benchmark_random_display_failure>"
            --artifacts "${CMAKE_CURRENT_BINARY_DIR}/random-display-benchmark-controls"
            --rounds 1 --mode controls)
        set_tests_properties(world.random_display_benchmark_controls PROPERTIES
            LABELS "public;integration;world;performance;ownership" TIMEOUT 420)
    endif()
    add_executable(mc_benchmark_block_static_getter tests/benchmarks/block_static_getter.c)
    target_link_libraries(mc_benchmark_block_static_getter PRIVATE
        mc_registry mc_c_atomics mc_build_options)
    add_executable(mc_benchmark_cache_validation tests/benchmarks/cache_validation.c)
    target_link_libraries(mc_benchmark_cache_validation PRIVATE mc_world mc_build_options)
    add_executable(mc_benchmark_world_queries tests/benchmarks/world_queries.c)
    target_include_directories(mc_benchmark_world_queries PRIVATE src)
    target_link_libraries(mc_benchmark_world_queries PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    add_executable(mc_benchmark_provider_cache_scope tests/benchmarks/provider_cache_scope.c)
    target_include_directories(mc_benchmark_provider_cache_scope PRIVATE src src/platform/time)
    target_link_libraries(mc_benchmark_provider_cache_scope PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    add_executable(mc_benchmark_quiet_setter_noop tests/benchmarks/quiet_setter_noop.c)
    target_include_directories(mc_benchmark_quiet_setter_noop PRIVATE src src/platform/time)
    target_link_libraries(mc_benchmark_quiet_setter_noop PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    if(Python3_Interpreter_FOUND)
        add_test(NAME world.quiet_setter_benchmark_controls COMMAND Python3::Interpreter -B
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/benchmarks/quiet_setter_noop.py"
            --executable "$<TARGET_FILE:mc_benchmark_quiet_setter_noop>"
            --artifacts "${CMAKE_CURRENT_BINARY_DIR}/quiet-setter-benchmark-controls"
            --chunks 8 --depth 1 --setter block)
        set_tests_properties(world.quiet_setter_benchmark_controls PROPERTIES
            LABELS "public;integration;world;performance;ownership" TIMEOUT 150)
    endif()
    add_executable(mc_benchmark_light_drain tests/benchmarks/light_drain.c)
    target_include_directories(mc_benchmark_light_drain PRIVATE src)
    target_link_libraries(mc_benchmark_light_drain PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    add_executable(mc_benchmark_world_random_tick tests/benchmarks/world_random_tick.c)
    target_include_directories(mc_benchmark_world_random_tick PRIVATE src src/core/java)
    target_link_libraries(mc_benchmark_world_random_tick PRIVATE
        mc_simulation mc_resources mc_persistence mc_c_atomics mc_build_options)
    add_library(mc_benchmark_chunk_cache_workload OBJECT tests/benchmarks/chunk_cache.c)
    target_include_directories(mc_benchmark_chunk_cache_workload PRIVATE src)
    target_link_libraries(mc_benchmark_chunk_cache_workload PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    foreach(_mc_cache_adapter IN ITEMS public failure)
        add_executable("mc_benchmark_chunk_cache_${_mc_cache_adapter}"
            "tests/benchmarks/chunk_cache_${_mc_cache_adapter}.c"
            $<TARGET_OBJECTS:mc_benchmark_chunk_cache_workload>)
        target_include_directories("mc_benchmark_chunk_cache_${_mc_cache_adapter}" PRIVATE src)
        target_link_libraries("mc_benchmark_chunk_cache_${_mc_cache_adapter}" PRIVATE
            mc_simulation mc_persistence mc_c_atomics mc_build_options)
    endforeach()
    unset(_mc_cache_adapter)
    add_library(mc_benchmark_chunk_cache_metadata_workload OBJECT
        tests/benchmarks/chunk_cache_metadata.c)
    target_include_directories(mc_benchmark_chunk_cache_metadata_workload PRIVATE src)
    target_link_libraries(mc_benchmark_chunk_cache_metadata_workload PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    foreach(_mc_metadata_adapter IN ITEMS public failure)
        add_executable("mc_benchmark_chunk_cache_metadata_${_mc_metadata_adapter}"
            "tests/benchmarks/chunk_cache_metadata_${_mc_metadata_adapter}.c"
            $<TARGET_OBJECTS:mc_benchmark_chunk_cache_metadata_workload>)
        target_include_directories("mc_benchmark_chunk_cache_metadata_${_mc_metadata_adapter}"
            PRIVATE src)
        target_link_libraries("mc_benchmark_chunk_cache_metadata_${_mc_metadata_adapter}" PRIVATE
            mc_simulation mc_persistence mc_c_atomics mc_build_options)
        set_target_properties("mc_benchmark_chunk_cache_metadata_${_mc_metadata_adapter}"
            PROPERTIES MC_NO_SHELL32_DELAYLOAD TRUE)
    endforeach()
    unset(_mc_metadata_adapter)
endif()

# One compiled workload and two typed function-pointer tables. Candidate adapters
# share production source bodies; no copied getter is benchmarked here.
if(MC_BUILD_BENCHMARKS AND BUILD_TESTING AND TARGET mc_simulation)
    add_library(mc_benchmark_chunk_cache_render_workload OBJECT
        tests/benchmarks/chunk_cache_render.c)
    target_include_directories(mc_benchmark_chunk_cache_render_workload PRIVATE src)
    target_link_libraries(mc_benchmark_chunk_cache_render_workload PRIVATE
        mc_simulation mc_persistence mc_c_atomics mc_build_options)
    foreach(_mc_render_adapter IN ITEMS public failure)
        add_executable("mc_benchmark_chunk_cache_render_${_mc_render_adapter}"
            "tests/benchmarks/chunk_cache_render_${_mc_render_adapter}.c"
            $<TARGET_OBJECTS:mc_benchmark_chunk_cache_render_workload>)
        target_include_directories("mc_benchmark_chunk_cache_render_${_mc_render_adapter}"
            PRIVATE src)
        target_link_libraries("mc_benchmark_chunk_cache_render_${_mc_render_adapter}" PRIVATE
            mc_simulation mc_persistence mc_c_atomics mc_build_options)
        set_target_properties("mc_benchmark_chunk_cache_render_${_mc_render_adapter}"
            PROPERTIES MC_NO_SHELL32_DELAYLOAD TRUE)
    endforeach()
    unset(_mc_render_adapter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME world.chunk_cache_render_benchmark_controls COMMAND Python3::Interpreter -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/world/benchmark_chunk_cache_render.py"
            --executable "public=$<TARGET_FILE:mc_benchmark_chunk_cache_render_public>"
            --executable "failure=$<TARGET_FILE:mc_benchmark_chunk_cache_render_failure>"
            --artifacts "${CMAKE_CURRENT_BINARY_DIR}/chunk-cache-render-benchmark-controls"
            --rounds 1 --mode controls)
        set_tests_properties(world.chunk_cache_render_benchmark_controls PROPERTIES
            LABELS "public;integration;world;performance;ownership" TIMEOUT 240)
    endif()
endif()

# The workload is compiled once. The detailed baseline compiles the same
# production leaf bodies with target-local symbol and getter aliases.
if(MC_BUILD_BENCHMARKS AND BUILD_TESTING AND TARGET mc_simulation)
    add_library(mc_benchmark_random_blocks_workload OBJECT tests/benchmarks/random_blocks.c)
    target_include_directories(mc_benchmark_random_blocks_workload PRIVATE src src/core/java)
    target_link_libraries(mc_benchmark_random_blocks_workload PRIVATE
        mc_simulation mc_resources mc_persistence mc_c_atomics mc_build_options)
    add_library(mc_benchmark_random_blocks_detailed_body OBJECT
        src/world/runtime/mutation/random_blocks.c)
    target_include_directories(mc_benchmark_random_blocks_detailed_body PRIVATE
        src/platform/time include src/client/startup)
    target_link_libraries(mc_benchmark_random_blocks_detailed_body PRIVATE
        mc_simulation mc_c_atomics mc_build_options)
    target_compile_definitions(mc_benchmark_random_blocks_detailed_body PRIVATE
        mc_world_mutation_grass_tick=mc_benchmark_detailed_grass_tick
        mc_world_mutation_leaves_tick=mc_benchmark_detailed_leaves_tick
        mc_world_mutation_ice_tick=mc_benchmark_detailed_ice_tick
        mc_world_mutation_snow_block_tick=mc_benchmark_detailed_snow_block_tick
        mc_world_runtime_block_get_failure=mc_world_runtime_block_get_detailed
        mc_world_runtime_metadata_get_failure=mc_world_runtime_metadata_get_detailed)
    foreach(_mc_random_blocks_adapter IN ITEMS detailed failure)
        add_executable("mc_benchmark_random_blocks_${_mc_random_blocks_adapter}"
            "tests/benchmarks/random_blocks_${_mc_random_blocks_adapter}.c"
            $<TARGET_OBJECTS:mc_benchmark_random_blocks_workload>)
        target_include_directories("mc_benchmark_random_blocks_${_mc_random_blocks_adapter}"
            PRIVATE src)
        target_link_libraries("mc_benchmark_random_blocks_${_mc_random_blocks_adapter}" PRIVATE
            mc_simulation mc_resources mc_persistence mc_c_atomics mc_build_options)
        set_target_properties("mc_benchmark_random_blocks_${_mc_random_blocks_adapter}"
            PROPERTIES MC_NO_SHELL32_DELAYLOAD TRUE)
    endforeach()
    unset(_mc_random_blocks_adapter)
    target_sources(mc_benchmark_random_blocks_detailed PRIVATE
        $<TARGET_OBJECTS:mc_benchmark_random_blocks_detailed_body>)
    if(Python3_Interpreter_FOUND)
        add_test(NAME world.random_blocks_benchmark_controls COMMAND Python3::Interpreter -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/tools/world/benchmark_random_blocks.py"
            --executable "detailed=$<TARGET_FILE:mc_benchmark_random_blocks_detailed>"
            --executable "failure=$<TARGET_FILE:mc_benchmark_random_blocks_failure>"
            --artifacts "${CMAKE_CURRENT_BINARY_DIR}/random-blocks-benchmark-controls"
            --rounds 1 --mode controls)
        set_tests_properties(world.random_blocks_benchmark_controls PROPERTIES
            LABELS "public;integration;world;performance;ownership" TIMEOUT 240)
    endif()
endif()
