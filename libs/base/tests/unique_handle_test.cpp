#include <robot_studio/base/unique_handle.hpp>

#include <gtest/gtest.h>

#include <cstdlib>
#include <type_traits>
#include <utility>
#include <vector>

namespace robot_studio::base
{
namespace
{

/**
 * @brief Fake handle type: plain ints, -1 means "no handle".
 * Every close() is recorded so the tests can check each handle
 * is closed exactly once.
 */
struct FakeTraits
{
    using Handle = int;

    static constexpr Handle invalid() noexcept { return -1; }
    static void close(Handle handle) noexcept
    {
        // close() must be noexcept, but recording into a vector may allocate.
        // In this test fake, running out of memory simply ends the test run.
        try
        {
            closed().push_back(handle);
        }
        catch (...)
        {
            std::abort();
        }
    }

    static std::vector<Handle>& closed() noexcept
    {
        static std::vector<Handle> handles;
        return handles;
    }
};

using FakeHandle = UniqueHandle<FakeTraits>;

static_assert(
    sizeof(FakeHandle) == sizeof(int),
    "UniqueHandle must add no overhead"
);
static_assert(
    !std::is_copy_constructible_v<FakeHandle>,
    "ownership must not be copied"
);
static_assert(
    !std::is_copy_assignable_v<FakeHandle>,
    "ownership must not be copied"
);
static_assert(std::is_nothrow_move_constructible_v<FakeHandle>);
static_assert(std::is_nothrow_move_assignable_v<FakeHandle>);

class UniqueHandleTest : public ::testing::Test
{
protected:
    void SetUp() override { FakeTraits::closed().clear(); }
    static const std::vector<int>& closed() { return FakeTraits::closed(); }
};

TEST_F(UniqueHandleTest, DefaultConstructedOwnsNothing)
{
    {
        const FakeHandle handle;
        EXPECT_FALSE(handle.is_valid());
        EXPECT_FALSE(handle);
        EXPECT_EQ(handle.get(), -1);
    }
    EXPECT_TRUE(closed().empty());
}

TEST_F(UniqueHandleTest, ClosesOwnedHandleExactlyOnceOnDestruction)
{
    {
        const FakeHandle handle{7};
        EXPECT_TRUE(handle.is_valid());
        EXPECT_EQ(handle.get(), 7);
    }
    EXPECT_EQ(closed(), std::vector<int>{7});
}

TEST_F(UniqueHandleTest, ReleaseGivesUpOwnershipWithoutClosing)
{
    int raw = -1;
    {
        FakeHandle handle{7};
        raw = handle.release();
        EXPECT_FALSE(handle.is_valid());
    }
    EXPECT_EQ(raw, 7);
    EXPECT_TRUE(closed().empty());
}

TEST_F(UniqueHandleTest, ResetClosesPreviousHandleAndTakesNewOne)
{
    {
        FakeHandle handle{7};
        handle.reset(8);
        EXPECT_EQ(closed(), std::vector<int>{7});
        EXPECT_EQ(handle.get(), 8);
    }
    EXPECT_EQ(closed(), (std::vector<int>{7, 8}));
}

TEST_F(UniqueHandleTest, MoveConstructionTransfersOwnership)
{
    {
        FakeHandle source{7};
        const FakeHandle target{std::move(source)};
        // A moved-from UniqueHandle is guaranteed to be empty.
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
        EXPECT_FALSE(source.is_valid());
        EXPECT_EQ(target.get(), 7);
    }
    EXPECT_EQ(closed(), std::vector<int>{7});
}

TEST_F(UniqueHandleTest, MoveAssignmentClosesTargetsPreviousHandle)
{
    {
        FakeHandle source{7};
        FakeHandle target{8};
        target = std::move(source);
        EXPECT_EQ(closed(), std::vector<int>{8});
        EXPECT_EQ(target.get(), 7);
    }
    EXPECT_EQ(closed(), (std::vector<int>{8, 7}));
}

TEST(UniqueHandleDeathTest, ResettingToTheOwnedHandleIsAProgrammerError)
{
#if RS_ENABLE_ASSERTS
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    EXPECT_DEATH(
        {
            FakeHandle handle{7};
            handle.reset(handle.get());
        },
        "already owned"
    );
#else
    GTEST_SKIP() << "RS_ASSERT is disabled in this build type";
#endif
}

}  // namespace
}  // namespace robot_studio::base
