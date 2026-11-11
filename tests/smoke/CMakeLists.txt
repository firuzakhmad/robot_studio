# Smoke tests: prove the toolchain, GoogleTest and CTest are wired up correctly,
# and that the C++20 features the project depends on compile and behave.
add_executable(smoke_tests toolchain_test.cpp)

target_link_libraries(smoke_tests PRIVATE GTest::gtest_main)
robot_studio_set_warnings(smoke_tests)
robot_studio_enable_sanitizers(smoke_tests)

# Ask the test binary which tests it contains, and register each one with CTest.
gtest_discover_tests(smoke_tests)