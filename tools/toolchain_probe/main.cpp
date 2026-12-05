// Robot Studio toolchain probe.
// Reports compiler, standard library, CPU architecture and the availability
// of the C++ library features the project plans to use.

#include <cstdlib>
#include <exception>
#include <iostream>
#include <version>  // Defines the __cpp_lib_* feature-test macros.

#if defined(__cpp_lib_format)
#include <format>
#endif

namespace
{

// Feature-test macros are only defined when a feature exists, so we convert
// each one into a constant that is 0 when the feature is missing.
#if defined(__cpp_lib_format)
constexpr long kFormat = __cpp_lib_format;
#else
constexpr long kFormat = 0;
#endif

#if defined(__cpp_lib_jthread)
constexpr long kJthread = __cpp_lib_jthread;
#else
constexpr long kJthread = 0;
#endif

#if defined(__cpp_lib_source_location)
constexpr long kSourceLocation = __cpp_lib_source_location;
#else
constexpr long kSourceLocation = 0;
#endif

#if defined(__cpp_lib_span)
constexpr long kSpan = __cpp_lib_span;
#else
constexpr long kSpan = 0;
#endif

#if defined(__cpp_lib_expected)
constexpr long kExpected =
    __cpp_lib_expected;  // C++23, reported for information
#else
constexpr long kExpected = 0;
#endif

// MSVC reports __cplusplus as 199711L unless /Zc:__cplusplus is set;
// _MSVC_LANG always holds the real value.
#if defined(_MSVC_LANG)
constexpr long kCppVersion = _MSVC_LANG;
#else
constexpr long kCppVersion = __cplusplus;
#endif

void report(const char* name, long value)
{
    std::cout << "  " << name << ": ";
    if (value != 0)
    {
        std::cout << "yes (" << value << ")\n";
    }
    else
    {
        std::cout << "NO\n";
    }
}

void run()
{
    std::cout << "Robot Studio toolchain probe\n\n";

#if defined(__apple_build_version__)
    std::cout << "Compiler       : Apple Clang " << __clang_major__ << '.'
              << __clang_minor__ << '.' << __clang_patchlevel__ << '\n';
#elif defined(__clang__)
    std::cout << "Compiler       : Clang " << __clang_major__ << '.'
              << __clang_minor__ << '.' << __clang_patchlevel__ << '\n';
#elif defined(__GNUC__)
    std::cout << "Compiler       : GCC " << __GNUC__ << '.' << __GNUC_MINOR__
              << '.' << __GNUC_PATCHLEVEL__ << '\n';
#elif defined(_MSC_VER)
    std::cout << "Compiler       : MSVC " << _MSC_VER << '\n';
#else
    std::cout << "Compiler       : unknown\n";
#endif

#if defined(_LIBCPP_VERSION)
    std::cout << "Standard lib   : libc++ " << _LIBCPP_VERSION << '\n';
#elif defined(__GLIBCXX__)
    std::cout << "Standard lib   : libstdc++ " << __GLIBCXX__ << '\n';
#elif defined(_MSVC_STL_VERSION)
    std::cout << "Standard lib   : MSVC STL " << _MSVC_STL_VERSION << '\n';
#else
    std::cout << "Standard lib   : unknown\n";
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
    std::cout << "Architecture   : arm64\n";
#elif defined(__x86_64__) || defined(_M_X64)
    std::cout << "Architecture   : x86_64\n";
#else
    std::cout << "Architecture   : other\n";
#endif

    std::cout << "C++ standard   : " << kCppVersion << "\n\n";

    std::cout << "Library features:\n";
    report("std::format         ", kFormat);
    report("std::jthread        ", kJthread);
    report("std::source_location", kSourceLocation);
    report("std::span           ", kSpan);
    report("std::expected (C++23)", kExpected);

#if defined(__cpp_lib_format)
    // Prove std::format actually compiles and links, not just that the macro
    // exists.
    std::cout << '\n'
              << std::format("std::format check: {} + {} = {}", 2, 3, 2 + 3)
              << '\n';
#endif
}

}  // namespace

int main()
{
    try
    {
        run();
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        std::cerr << "toolchain_probe: " << error.what() << '\n';
    }
    catch (...)
    {
        std::cerr << "toolchain_probe: unknown error\n";
    }
    return EXIT_FAILURE;
}
