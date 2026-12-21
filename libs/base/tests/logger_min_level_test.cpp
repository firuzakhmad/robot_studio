#define RS_LOG_MIN_LEVEL Warning
#include <robot_studio/base/logger.hpp>

#include <gtest/gtest.h>

#include <memory>

namespace robot_studio::base
{
namespace
{

class CountingSink : public LogSink
{
public:
    void write(const LogRecord& /*record*/) override { ++m_count; }

    [[nodiscard]] int count() const { return m_count; }

private:
    int m_count = 0;
};

TEST(LoggerMinLevel, LevelsBelowMinimumAreRemovedAtCompileTime)
{
    Logger logger{LogLevel::Trace};
    const auto sink = std::make_shared<CountingSink>();
    logger.add_sink(sink);
    int evaluations = 0;
    const auto evaluate = [&evaluations] { return ++evaluations; };

    RS_LOG(logger, Info, "removed {}", evaluate());
    EXPECT_EQ(sink->count(), 0);
    EXPECT_EQ(evaluations, 0);

    RS_LOG(logger, Warning, "kept {}", evaluate());
    EXPECT_EQ(sink->count(), 1);
    EXPECT_EQ(evaluations, 1);
}

}  // namespace
}  // namespace robot_studio::base
