#include <robot_studio/base/scope_guard.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace robot_studio::base
{
namespace
{

TEST(ScopeGuard, RunsCallbackWhenScopeEnds)
{
    int runs = 0;
    {
        const auto guard = ScopeGuard{[&runs]() noexcept { ++runs; }};
        EXPECT_EQ(runs, 0);
    }
    EXPECT_EQ(runs, 1);
}

TEST(ScopeGuard, DismissedGuardDoesNotRun)
{
    int runs = 0;
    {
        auto guard = ScopeGuard{[&runs]() noexcept { ++runs; }};
        guard.dismiss();
    }
    EXPECT_EQ(runs, 0);
}

TEST(ScopeGuard, RunsWhenScopeIsLeftByException)
{
    int runs = 0;
    const auto throw_inside_guarded_scope = [&runs]
    {
        const auto guard = ScopeGuard{[&runs]() noexcept { ++runs; }};
        throw std::runtime_error("operation failed");
    };

    EXPECT_THROW(throw_inside_guarded_scope(), std::runtime_error);
    EXPECT_EQ(runs, 1);
}

TEST(ScopeGuard, GuardsRunInReverseOrderOfCreation)
{
    int order = 0;
    {
        const auto first =
            ScopeGuard{[&order]() noexcept { order = (order * 10) + 1; }};
        const auto second =
            ScopeGuard{[&order]() noexcept { order = (order * 10) + 2; }};
        const auto third =
            ScopeGuard{[&order]() noexcept { order = (order * 10) + 3; }};
    }
    EXPECT_EQ(order, 321);
}

}  // namespace
}  // namespace robot_studio::base
