#include <robot_studio/base/error.hpp>
#include <robot_studio/base/result.hpp>

#include <gtest/gtest.h>

#include <charconv>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace robot_studio::base
{
namespace
{

Result<int> parse_channel(std::string_view text)
{
    if (text.empty())
    {
        return Unexpected{Error{
            .code = ErrorCode::InvalidArgument,
            .message = "Channel cannot be empty",
        }};
    }

    int channel{0};
    const char* const first = std::to_address(text.begin());
    const char* const last = std::to_address(text.end());
    const auto [end, error] = std::from_chars(first, last, channel);

    if (error != std::errc{} || end != last)
    {
        return Unexpected{Error{
            .code = ErrorCode::InvalidArgument,
            .message = "Invalid channel: '" + std::string{text} + "'",
        }};
    }

    if (channel < 0 || channel > 31)
    {
        return Unexpected{Error{
            .code = ErrorCode::InvalidArgument,
            .message =
                "Channel out of range (0..31): " + std::to_string(channel),
        }};
    }

    return channel;
}

Status open_port(bool succeed)
{
    if (!succeed)
    {
        return Unexpected{Error{
            .code = ErrorCode::NotFound,
            .message = "no such port",
        }};
    }

    return {};
}

TEST(Result, HoldsValueOnSuccess)
{
    const Result<int> result = parse_channel("12");
    ASSERT_TRUE(result.has_value());
    ASSERT_TRUE(result);
    EXPECT_EQ(result.value(), 12);
    EXPECT_EQ(*result, 12);
}

TEST(Result, HoldsErrorOnFailure)
{
    const Result<int> result = parse_channel("abc");
    ASSERT_FALSE(result.has_value());
    ASSERT_FALSE(result);
    ASSERT_EQ(result.error().code, ErrorCode::InvalidArgument);
    EXPECT_EQ(result.error().message, "Invalid channel: 'abc'");
}

TEST(Result, DistinguishesDifferentFailures)
{
    EXPECT_EQ(parse_channel("").error().message, "Channel cannot be empty");
    EXPECT_EQ(
        parse_channel("40").error().message,
        "Channel out of range (0..31): 40"
    );
    EXPECT_EQ(parse_channel("12x").error().message, "Invalid channel: '12x'");
}

TEST(Result, ValueOrReturnsFallbackOnlyOnError)
{
    EXPECT_EQ(parse_channel("7").value_or(0), 7);
    EXPECT_EQ(parse_channel("bad").value_or(0), 0);
}

TEST(Result, ArrowOperatorAccessesMembers)
{
    const Result<std::string> result = std::string{"servo"};
    EXPECT_EQ(result->size(), 5U);
}

TEST(Result, SupportsMoveOnlyValues)
{
    Result<std::unique_ptr<int>> result = std::make_unique<int>(42);
    const std::unique_ptr<int> owned = std::move(result).value();
    ASSERT_NE(owned, nullptr);
    EXPECT_EQ(*owned, 42);
}

TEST(Result, WorksWhenValueAndErrorHaveTheSameType)
{
    const Result<std::string, std::string> ok = std::string{"value"};
    const Result<std::string, std::string> failed =
        Unexpected{std::string{"error"}};
    EXPECT_EQ(ok.value(), "value");
    EXPECT_EQ(failed.error(), "error");
}

TEST(Result, SupportsMoveOnlyErrors)
{
    Result<int, std::unique_ptr<int>> failed =
        Unexpected{std::make_unique<int>(7)};
    const std::unique_ptr<int> error = std::move(failed).error();
    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, 7);
}

TEST(Status, DefaultIsSuccess)
{
    const Status status = open_port(true);
    EXPECT_TRUE(status.has_value());
}

TEST(Status, CarriesErrorOnFailure)
{
    const Status status = open_port(false);
    ASSERT_FALSE(status);
    EXPECT_EQ(
        status.error(),
        (Error{.code = ErrorCode::NotFound, .message = "no such port"})
    );
}

TEST(ErrorCode, HasReadableNames)
{
    EXPECT_EQ(to_string(ErrorCode::InvalidArgument), "invalid argument");
    EXPECT_EQ(to_string(ErrorCode::NotFound), "not found");
    EXPECT_EQ(to_string(ErrorCode::Io), "I/O error");
    EXPECT_EQ(to_string(ErrorCode::Timeout), "timeout");
    EXPECT_EQ(to_string(ErrorCode::Unsupported), "unsupported");
}

TEST(ResultDeathTest, ValueOnErrorIsAProgrammerErrorInEveryBuild)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    const Result<int> result = parse_channel("bad");
    EXPECT_DEATH(
        static_cast<void>(result.value()),
        "value\\(\\) called on an error"
    );
}

TEST(ResultDeathTest, ErrorOnValueIsAProgrammerErrorInEveryBuild)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    const Result<int> result = parse_channel("3");
    EXPECT_DEATH(
        static_cast<void>(result.error()),
        "error\\(\\) called on a value"
    );
}

}  // namespace
}  // namespace robot_studio::base
