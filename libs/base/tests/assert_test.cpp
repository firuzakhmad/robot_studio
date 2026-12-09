/**
 * @file assert_test.cpp
 * @brief Tests assertion behavior when assertions are enabled.
 *
 * Tests run with RS_ENABLE_ASSERTS=1, independently of the build type.
 */
#define RS_ENABLE_ASSERTS 1
#include <robot_studio/base/assert.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

namespace robot_studio::base
{
namespace
{

// Thrown by the test handler so a failed assertion can be inspected
// without terminating the test program. Copies the data, because the
// views in AssertionFailure are only valid during the handler call.
class CapturedFailure : public std::runtime_error
{
public:
    explicit CapturedFailure(const AssertionFailure& failure)
        : std::runtime_error(std::string{failure.message}),
          expression(failure.expression),
          message(failure.message),
          file(failure.location.file_name()),
          line(failure.location.line())
    {
    }

    std::string expression;
    std::string message;
    std::string file;
    unsigned line = 0;
};

void throwing_handler(const AssertionFailure& failure)
{
    throw CapturedFailure{failure};
}

// Installs a handler for the lifetime of one test and restores the previous
// one afterwards, even if the test fails or throws (RAII).
class ScopedAssertHandler
{
public:
    explicit ScopedAssertHandler(AssertHandler handler)
        : m_previous(set_assert_handler(handler))
    {
    }
    ~ScopedAssertHandler() { set_assert_handler(m_previous); }

    ScopedAssertHandler(const ScopedAssertHandler&) = delete;
    ScopedAssertHandler& operator=(const ScopedAssertHandler&) = delete;
    ScopedAssertHandler(ScopedAssertHandler&&) = delete;
    ScopedAssertHandler& operator=(ScopedAssertHandler&&) = delete;

private:
    AssertHandler m_previous;
};

TEST(Assert, PassingAssertionEvaluatesConditionExactlyOnce)
{
    int evaluations = 0;
    const auto evaluate = [&evaluations] { return ++evaluations; };
    RS_ASSERT(evaluate() == 1, "must be evaluated once");
    EXPECT_EQ(evaluations, 1);
}

TEST(Assert, FailureReportsExpressionMessageAndLocation)
{
    const ScopedAssertHandler guard{&throwing_handler};
    const int pulse_us = 3000;

    try
    {
        RS_ASSERT(
            pulse_us <= 2500,
            "pulse {} us exceeds {} us",
            pulse_us,
            2500
        );
        FAIL() << "RS_ASSERT did not fire";
    }
    catch (const CapturedFailure& failure)
    {
        EXPECT_EQ(failure.expression, "pulse_us <= 2500");
        EXPECT_EQ(failure.message, "pulse 3000 us exceeds 2500 us");
        EXPECT_NE(failure.file.find("assert_test.cpp"), std::string::npos);
        EXPECT_GT(failure.line, 0U);
    }
}

TEST(Assert, MessageArgumentsAreNotEvaluatedWhenConditionHolds)
{
    int formatted = 0;
    RS_ASSERT(formatted == 0, "value {}", ++formatted);
    EXPECT_EQ(formatted, 0);
}

TEST(Assert, SetHandlerReturnsPreviousHandler)
{
    const AssertHandler original = set_assert_handler(&throwing_handler);
    EXPECT_EQ(set_assert_handler(original), &throwing_handler);
}

TEST(AssertDeathTest, DefaultHandlerPrintsDiagnosticAndAborts)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    EXPECT_DEATH(
        RS_ASSERT(1 + 1 == 3, "math is broken: {}", 42),
        "Assertion failed: 1 \\+ 1 == 3 \\| math is broken: 42 \\| at "
        ".*assert_test\\.cpp"
    );
}

TEST(AssertDeathTest, HandlerThatReturnsStillAborts)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    EXPECT_DEATH(
        {
            set_assert_handler([](const AssertionFailure&) {});
            RS_VERIFY(false, "must not continue");
        },
        ""
    );
}

}  // namespace
}  // namespace robot_studio::base
