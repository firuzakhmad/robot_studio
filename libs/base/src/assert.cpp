#include <robot_studio/base/assert.hpp>

#include <atomic>
#include <cstdlib>
#include <iostream>

namespace robot_studio::base
{
namespace
{

void default_assert_handler(const AssertionFailure& failure)
{
    std::cerr << "Assertion failed: " << failure.expression << " | "
              << failure.message << " | at " << failure.location.file_name()
              << ':' << failure.location.line() << " in "
              << failure.location.function_name() << '\n';
}

// A function-local static is initialized on first use, so it is safe to call
// set_assert_handler() even during static initialization of other files.
std::atomic<AssertHandler>& handler_slot() noexcept
{
    static std::atomic<AssertHandler> slot{nullptr};
    return slot;
}

}  // namespace

AssertHandler set_assert_handler(AssertHandler handler) noexcept
{
    return handler_slot().exchange(handler);
}

namespace detail
{

void assertion_failed(
    std::string_view expression,
    std::string_view message,
    const std::source_location& location
)
{
    const AssertionFailure failure{
        .expression = expression,
        .message = message,
        .location = location,
    };

    AssertHandler handler = handler_slot().load();
    if (handler == nullptr)
    {
        handler = &default_assert_handler;
    }
    handler(failure);

    // A handler that returns normally is not allowed to continue execution.
    std::abort();
}

}  // namespace detail
}  // namespace robot_studio::base
