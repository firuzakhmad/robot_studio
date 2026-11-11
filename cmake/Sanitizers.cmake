# Sanitizers.cmake
#
# Provides:
#   robot_studio_enable_sanitizers(<target>)
#
# Sanitizers add runtime checks that stop the program with a detailed report
# when undefined behaviour or memory/thread errors actually happen:
#   ASan  - AddressSanitizer: out-of-bounds access, use-after-free, double free
#   UBSan - UndefinedBehaviorSanitizer: signed overflow, bad shifts, null deref, ...
#   TSan  - ThreadSanitizer: data races between threads
# They slow the program down (ASan ~2x, TSan ~5-15x), so they are opt-in.

option(ROBOT_STUDIO_ENABLE_ASAN  "Enable AddressSanitizer"            OFF)
option(ROBOT_STUDIO_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer"  OFF)
option(ROBOT_STUDIO_ENABLE_TSAN  "Enable ThreadSanitizer"             OFF)

if(ROBOT_STUDIO_ENABLE_TSAN AND ROBOT_STUDIO_ENABLE_ASAN)
    message(FATAL_ERROR "ThreadSanitizer cannot be combined with AddressSanitizer. Enable one at a time.")
endif()

function(robot_studio_enable_sanitizers target)
    if(MSVC)
        # MSVC supports AddressSanitizer only.
        if(ROBOT_STUDIO_ENABLE_ASAN)
            target_compile_options(${target} PRIVATE /fsanitize=address)
        endif()
        if(ROBOT_STUDIO_ENABLE_UBSAN OR ROBOT_STUDIO_ENABLE_TSAN)
            message(WARNING "MSVC supports only AddressSanitizer; UBSan/TSan ignored for ${target}.")
        endif()
        return()
    endif()

    set(sanitizers "")
    if(ROBOT_STUDIO_ENABLE_ASAN)
        list(APPEND sanitizers address)
    endif()
    if(ROBOT_STUDIO_ENABLE_UBSAN)
        list(APPEND sanitizers undefined)
    endif()
    if(ROBOT_STUDIO_ENABLE_TSAN)
        list(APPEND sanitizers thread)
    endif()

    if(NOT sanitizers)
        return()
    endif()

    list(JOIN sanitizers "," sanitizer_list)
    set(flags
        -fsanitize=${sanitizer_list}
        -fno-omit-frame-pointer           # readable stack traces in reports
    )
    if(ROBOT_STUDIO_ENABLE_UBSAN)
        list(APPEND flags -fno-sanitize-recover=undefined)  # stop at the first UB, don't continue
    endif()

    # Sanitizers need the flag both when compiling and when linking.
    target_compile_options(${target} PRIVATE ${flags})
    target_link_options(${target} PRIVATE ${flags})
endfunction()