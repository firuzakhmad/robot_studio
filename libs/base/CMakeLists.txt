add_library(robot_studio_base
    src/assert.cpp
    src/logger.cpp
)
add_library(robot_studio::base ALIAS robot_studio_base)

target_include_directories(robot_studio_base PUBLIC include)

target_compile_features(robot_studio_base PUBLIC cxx_std_20)

target_compile_options(robot_studio_base PUBLIC
    $<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor /Zc:__cplusplus /utf-8>
)


robot_studio_set_warnings(robot_studio_base)
robot_studio_enable_sanitizers(robot_studio_base)

if(ROBOT_STUDIO_BUILD_TESTS)
    add_subdirectory(tests)
endif()
