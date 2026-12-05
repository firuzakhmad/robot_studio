/**
 * @file assert_disabled_test.cpp
 * @brief Tests assertion behavior when assertions are disabled.
 *
 * Tests run with RS_ENABLE_ASSERTS=0, independently of the build type.
 */
#define RS_ENABLE_ASSERTS 0
#include <robot_studio/base/assert.hpp>

#include <gtest/gtest.h>

namespace robot_studio::base
{
namespace
{

TEST(AssertDisabled, ConditionIsNotEvaluated)
{
    // The side effect is deliberate: it proves a disabled RS_ASSERT never
    // evaluates its condition. In normal code, these warnings point at real
    // bugs. NOLINTNEXTLINE(misc-const-correctness)
    int evaluations = 0;
    // NOLINTNEXTLINE(bugprone-assert-side-effect)
    RS_ASSERT(++evaluations == 100, "never checked");
    EXPECT_EQ(evaluations, 0);
}

TEST(AssertDisabledDeathTest, VerifyIsAlwaysChecked)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    EXPECT_DEATH(
        RS_VERIFY(false, "verify is active in every build"),
        "verify is active in every build"
    );
}

}  // namespace
}  // namespace robot_studio::base
