include_guard(GLOBAL)
if(BUILD_TESTING)
    add_executable(mc_test_door_placement tests/item/use/door/reference.c)
    target_include_directories(mc_test_door_placement PRIVATE src src/platform/time)
    target_link_libraries(mc_test_door_placement PRIVATE mc_client_singleplayer_controller
        mc_resources mc_persistence mc_c_atomics mc_math_classes mc_build_options)

    include(${CMAKE_CURRENT_LIST_DIR}/iron_door_pulse.cmake)

    foreach(entry IN ITEMS placement activation)
        set(packet "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/item/door_placement")
        if(entry STREQUAL "activation")
            string(APPEND packet "/activation")
        endif()
        add_test(NAME "item.door_${entry}" COMMAND Python3::Interpreter -B
            "${packet}/compare.py" --executable "$<TARGET_FILE:mc_test_door_placement>"
            --work-dir "${CMAKE_CURRENT_BINARY_DIR}/door-${entry}-reference")
        set_tests_properties("item.door_${entry}" PROPERTIES
            LABELS "public;integration;item;world;ownership" TIMEOUT 240)
        add_test(NAME "tools.door_${entry}_packet" COMMAND Python3::Interpreter -B
            "${packet}/compare.py" --self-test)
        add_test(NAME "tools.door_${entry}_packet_optimized" COMMAND Python3::Interpreter -B -O
            "${packet}/compare.py" --self-test)
        set_tests_properties("tools.door_${entry}_packet" "tools.door_${entry}_packet_optimized"
            PROPERTIES LABELS "public;unit;tools;inventory;item" TIMEOUT 90)
    endforeach()
endif()
