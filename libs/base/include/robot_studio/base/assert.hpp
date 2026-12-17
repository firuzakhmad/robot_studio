#ifndef ROBOT_STUDIO_BASE_ASSERT_HPP
#define ROBOT_STUDIO_BASE_ASSERT_HPP

/**
 * @file assert.hpp
 * @brief Runtime assertions for detecting programmer errors.
 *
 * Provides two assertion macros:
 * - RS_ASSERT: Enabled when RS_ENABLE_ASSERTS is 1 (by default, when
 *   NDEBUG is not defined). When disabled, the condition and message
 *   arguments are not evaluated.
 * - RS_VERIFY: Always enabled, regardless of build configuration.
 *
 * Assertion messages use std::format syntax and are formatted only when
 * an assertion fails. On failure, the installed assertion handler is
 * invoked. If the handler returns, the program is aborted.
 */

#include <format>
#include <source_location>
#include <string_view>

#ifndef RS_ENABLE_ASSERTS
#ifdef NDEBUG
#define RS_ENABLE_ASSERTS 0
#else
#define RS_ENABLE_ASSERTS 1
#endif
#endif

namespace robot_studio::base
{

/**
 * @brief Information about a failed assertion.
 *
 * The string views are valid only for the duration of the handler call.
 * Copy them if they need to outlive the call.
 */
struct AssertionFailure
{
    std::string_view expression;
    std::string_view message;
    std::source_location location;
};

/**
 * @brief Callback invoked when an assertion fails.
 *
 * The handler may terminate the program or throw an exception (e.g. in tests).
 * If it returns normally, the program is aborted.
 */
using AssertHandler = void (*)(const AssertionFailure& failure);

/**
 * @brief Installs an assertion handler.
 *
 * @param handler Handler to install. nullptr restores the default handler.
 * @return The previously installed handler.
 *
 * The default handler prints the assertion failure to stderr and aborts.
 * Thread-safe.
 */
AssertHandler set_assert_handler(AssertHandler handler) noexcept;

namespace detail
{

/**
 * @brief Reports a failed assertion.
 *
 * @note Called internally by RS_ASSERT and RS_VERIFY.
 */
[[noreturn]] void assertion_failed(
    std::string_view expression,
    std::string_view message,
    const std::source_location& location
);

}  // namespace detail
}  // namespace robot_studio::base

#if defined(_MSC_VER) && !defined(__clang__)
#define RS_DETAIL_CONSTANT_CONDITION_BEGIN \
    __pragma(warning(push)) __pragma(warning(disable : 4127))
#define RS_DETAIL_CONSTANT_CONDITION_END __pragma(warning(pop))
#else
#define RS_DETAIL_CONSTANT_CONDITION_BEGIN
#define RS_DETAIL_CONSTANT_CONDITION_END
#endif

#define RS_VERIFY(condition, ...)                           \
    do                                                      \
    {                                                       \
        RS_DETAIL_CONSTANT_CONDITION_BEGIN                  \
        if (!(condition)) [[unlikely]]                      \
        {                                                   \
            ::robot_studio::base::detail::assertion_failed( \
                #condition,                                 \
                ::std::format(__VA_ARGS__),                 \
                ::std::source_location::current()           \
            );                                              \
        }                                                   \
        RS_DETAIL_CONSTANT_CONDITION_BEGIN                  \
    } while (false)

#if RS_ENABLE_ASSERTS
#define RS_ASSERT(condition, ...) RS_VERIFY(condition, __VA_ARGS__)
#else
#define RS_ASSERT(condition, ...)                \
    do                                           \
    {                                            \
        static_cast<void>(sizeof(!(condition))); \
    } while (false)
#endif

#endif  // ROBOT_STUDIO_BASE_ASSERT_HPP
