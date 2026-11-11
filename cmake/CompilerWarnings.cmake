# CompilerWarnings.cmake
#
# Provides:
#   robot_studio_set_warnings(<target>)
#
# Applies a strict, portable warning set to one target. Warnings are PRIVATE:
# they apply when compiling this target's own sources, and are not forced on
# code that merely links to it (e.g. third-party users of our libraries).

option(ROBOT_STUDIO_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

function(robot_studio_set_warnings target)
    if(MSVC)
        set(warnings
            /W4             # high warning level (roughly -Wall -Wextra)
            /permissive-    # strict standard conformance
            /w14242         # conversion, possible loss of data
            /w14265         # class has virtual functions but non-virtual destructor
            /w14296         # expression is always true/false
            /w14826         # conversion is sign-extended
            /w14928         # illegal copy-initialization
        )
        set(as_error /WX)
    else()
        # Shared by Clang, Apple Clang and GCC.
        set(warnings
            -Wall
            -Wextra
            -Wpedantic            # reject non-standard extensions
            -Wshadow              # a variable hides another with the same name
            -Wconversion          # implicit conversions that may change a value
            -Wsign-conversion     # implicit signed <-> unsigned conversions
            -Wnon-virtual-dtor    # polymorphic class without virtual destructor
            -Wold-style-cast      # C-style casts: use static_cast and friends
            -Woverloaded-virtual  # a function hides a virtual function
            -Wcast-align          # casts that increase required alignment
            -Wnull-dereference
            -Wdouble-promotion    # float silently promoted to double
            -Wimplicit-fallthrough
            -Wformat=2            # printf-style format string problems
        )
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            list(APPEND warnings
                -Wmisleading-indentation
                -Wduplicated-cond
                -Wduplicated-branches
                -Wlogical-op
                -Wuseless-cast
            )
        endif()
        set(as_error -Werror)
    endif()

    if(ROBOT_STUDIO_WARNINGS_AS_ERRORS)
        list(APPEND warnings ${as_error})
    endif()

    target_compile_options(${target} PRIVATE ${warnings})
endfunction()