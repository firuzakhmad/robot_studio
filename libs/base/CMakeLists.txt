# robot_studio::base — foundation utilities used by every other module.
# Depends only on the C++ standard library.

add_library(robot_studio_base
    src/assert.cpp
)
add_library(robot_studio::base ALIAS robot_studio_base)

# PUBLIC: code that links robot_studio::base can #include <robot_studio/base/...>
target_include_directories(robot_studio_base PUBLIC include)

# PUBLIC: anyone using our headers needs C++20 too (they use std::format, std::source_location).
target_compile_features(robot_studio_base PUBLIC cxx_std_20)

robot_studio_set_warnings(robot_studio_base)
robot_studio_enable_sanitizers(robot_studio_base)

if(ROBOT_STUDIO_BUILD_TESTS)
    add_subdirectory(tests)
endif()
