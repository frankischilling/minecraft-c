include_guard(GLOBAL)

set(_slime_contact_compare "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/entity/slime_contact/compare.py")
add_test(NAME entity.slime_contact COMMAND Python3::Interpreter -B
    "${_slime_contact_compare}" --executable "$<TARGET_FILE:mc_test_player_action>"
    --work-dir "${CMAKE_CURRENT_BINARY_DIR}/slime-contact")
set_tests_properties(entity.slime_contact PROPERTIES
    LABELS "public;integration;entity;world;math;ownership" TIMEOUT 240)

add_test(NAME tools.slime_contact_packet COMMAND Python3::Interpreter -B
    "${_slime_contact_compare}" --self-test)
add_test(NAME tools.slime_contact_packet_optimized COMMAND Python3::Interpreter -B -O
    "${_slime_contact_compare}" --self-test)
set_tests_properties(tools.slime_contact_packet tools.slime_contact_packet_optimized
    PROPERTIES LABELS "public;unit;tools;entity" TIMEOUT 60)
unset(_slime_contact_compare)
