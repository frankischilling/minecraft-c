include_guard(GLOBAL)
if(NOT BUILD_TESTING)
    return()
endif()

add_executable(mc_test_bow_use tests/item/use/bow/reference.c)
target_include_directories(mc_test_bow_use PRIVATE src src/platform/time)
target_link_libraries(mc_test_bow_use PRIVATE mc_client_singleplayer_controller
    mc_resources mc_persistence mc_c_atomics mc_math_classes mc_build_options)

set(_bow_compare "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/item/bow_use/compare.py")
add_test(NAME item.bow_use COMMAND Python3::Interpreter -B "${_bow_compare}"
    --executable "$<TARGET_FILE:mc_test_bow_use>" --work-dir "${CMAKE_CURRENT_BINARY_DIR}/bow-use")
set_tests_properties(item.bow_use PROPERTIES
    LABELS "public;integration;item;entity;world;ownership" TIMEOUT 240)
add_test(NAME tools.bow_use_packet COMMAND Python3::Interpreter -B "${_bow_compare}" --self-test)
add_test(NAME tools.bow_use_packet_optimized COMMAND Python3::Interpreter -B -O
    "${_bow_compare}" --self-test)
set_tests_properties(tools.bow_use_packet tools.bow_use_packet_optimized PROPERTIES
    LABELS "public;unit;tools;item" TIMEOUT 60)
unset(_bow_compare)
