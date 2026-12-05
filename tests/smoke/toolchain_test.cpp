// Smoke tests for the toolchain.
// If one of these fails, the compiler or standard library on this machine
// does not support a feature Robot Studio relies on.

#include <gtest/gtest.h>

#include <array>
#include <format>
#include <numeric>
#include <source_location>
#include <span>
#include <string>
#include <thread>

namespace
{

int sum(std::span<const int> values)
{
    return std::accumulate(values.begin(), values.end(), 0);
}

}  // namespace

TEST(Toolchain, FormatProducesExpectedText)
{
    EXPECT_EQ(std::format("servo {} -> {} us", 3, 1500), "servo 3 -> 1500 us");
    EXPECT_EQ(std::format("{:.2f}", 1.5), "1.50");
}

TEST(Toolchain, SourceLocationReportsCurrentFunction)
{
    const auto location = std::source_location::current();
    EXPECT_GT(location.line(), 0U);
    EXPECT_NE(
        std::string{location.file_name()}.find("toolchain_test.cpp"),
        std::string::npos
    );
}

TEST(Toolchain, SpanViewsContiguousData)
{
    const std::array<int, 4> pulses{1000, 1500, 2000, 500};
    EXPECT_EQ(sum(pulses), 5000);
    EXPECT_EQ(sum(std::span{pulses}.first(2)), 2500);
}

TEST(Toolchain, JthreadJoinsAutomatically)
{
    int value = 0;
    {
        const std::jthread worker{[&value] { value = 42; }};
    }  // jthread joins here, in its destructor (RAII)
    EXPECT_EQ(value, 42);
}
