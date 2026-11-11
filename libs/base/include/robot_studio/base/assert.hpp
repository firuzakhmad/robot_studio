#ifndef ROBOT_STUDIO_BASE_ASSERT_HPP
#define ROBOT_STUDIO_BASE_ASSERT_HPP

/// @file
/// Runtime assertions for programmer errors.
///
/// - RS_ASSERT(condition, format, args...)  Checked only when RS_ENABLE_ASSERTS is 1
///   (by default: when NDEBUG is not defined, i.e. Debug builds). When disabled, the
///   condition and message are NOT evaluated, so they must not have side effects.
/// - RS_VERIFY(condition, format, args...)  Always checked, in every build type. Use it
///   for invariants whose violation must never be allowed to continue (e.g. safety).
///
/// The message uses std::format syntax and is only formatted when the check fails.
/// On failure the installed handler is called (see set_assert_handler); if it returns,
/// the program is aborted.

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

/// Everything known about a failed assertion. The views are only valid
/// during the handler call; copy them if they must outlive it.
struct AssertionFailure 
{
    std::string_view expression;
    std::string_view message;
    std::source_location location;
};

/// Called when an assertion fails. It must not return normally: it may abort,
/// or throw (useful in tests). If it returns, the program is aborted anyway.
using AssertHandler = void (*)(const AssertionFailure& failure);

/// Installs a handler for failed assertions and returns the previous one.
/// Passing nullptr restores the default handler (print to stderr, then abort).
/// Thread-safe.
AssertHandler set_assert_handler(
    AssertHandler handler
) noexcept;

namespace detail 
{

/// Reports a failed assertion. Called only by the RS_ASSERT / RS_VERIFY macros.
[[noreturn]] void assertion_failed(
    std::string_view expression, 
    std::string_view message,
    const std::source_location& location);

}  // namespace detail
}  // namespace robot_studio::base

// The do { ... } while (false) wrapper makes each macro behave like one statement,
// so it is safe in an unbraced if/else and requires a trailing semicolon.
#define RS_VERIFY(condition, ...)                                                           \
    do {                                                                                    \
        if (!(condition)) [[unlikely]]                                                      \
        {                                                                                   \
            ::robot_studio::base::detail::assertion_failed(                                 \
                #condition,                                                                 \
                ::std::format(__VA_ARGS__),                                                 \
                ::std::source_location::current()                                           \
            );                                                                              \
        }                                                                                   \
    } while (false)

#if RS_ENABLE_ASSERTS
#define RS_ASSERT(condition, ...) RS_VERIFY(condition, __VA_ARGS__)
#else
// Disabled: the condition is still compiled (so typos are caught) but never evaluated.
#define RS_ASSERT(condition, ...)                \
    do {                                         \
        static_cast<void>(sizeof(!(condition))); \
    } while (false)
#endif

#endif  // ROBOT_STUDIO_BASE_ASSERT_HPP
