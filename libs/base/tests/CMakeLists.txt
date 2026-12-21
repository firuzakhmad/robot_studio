add_executable(robot_studio_base_tests
    assert_test.cpp
    assert_disabled_test.cpp
    scope_guard_test.cpp
    unique_handle_test.cpp
    result_test.cpp
    logger_test.cpp
    logger_min_level_test.cpp
)

target_link_libraries(robot_studio_base_tests PRIVATE
    robot_studio::base
    GTest::gtest_main
)
robot_studio_set_warnings(robot_studio_base_tests)
robot_studio_enable_sanitizers(robot_studio_base_tests)

gtest_discover_tests(robot_studio_base_tests)
