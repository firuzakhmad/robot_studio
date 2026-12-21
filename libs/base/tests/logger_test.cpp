#include <robot_studio/base/logger.hpp>

#include "robot_studio/base/log_sink.hpp"
#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <source_location>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace robot_studio::base
{
namespace
{

struct CapturedRecord
{
    LogLevel level = LogLevel::Info;
    std::string message;
    unsigned line = 0;
};

class MemorySink : public LogSink
{
public:
    void write(const LogRecord& record) override
    {
        m_records.push_back(
            CapturedRecord{
                .level = record.level,
                .message = std::string{record.message},
                .line = record.location.line(),
            }
        );
    }

    [[nodiscard]] const std::vector<CapturedRecord>& records() const
    {
        return m_records;
    }

private:
    std::vector<CapturedRecord> m_records;
};

class ThrowingSink : public LogSink
{
public:
    void write(const LogRecord& /*record*/) override
    {
        throw std::runtime_error{"disk full"};
    }
};

TEST(LogLevel, HasReadableNames)
{
    EXPECT_EQ(to_string(LogLevel::Trace), "trace");
    EXPECT_EQ(to_string(LogLevel::Debug), "debug");
    EXPECT_EQ(to_string(LogLevel::Info), "info");
    EXPECT_EQ(to_string(LogLevel::Warning), "warning");
    EXPECT_EQ(to_string(LogLevel::Error), "error");
    EXPECT_EQ(to_string(LogLevel::Critical), "critical");
    EXPECT_EQ(to_string(LogLevel::Off), "off");
}

TEST(Logger, DeliversRecordToSink)
{
    Logger logger;
    const auto sink = std::make_shared<MemorySink>();
    logger.add_sink(sink);

    logger.write(LogLevel::Warning, "servo 3 overheating");

    ASSERT_EQ(sink->records().size(), 1U);
    EXPECT_EQ(sink->records().at(0).level, LogLevel::Warning);
    EXPECT_EQ(sink->records().at(0).message, "servo 3 overheating");
}

TEST(Logger, FiltersRecordsBelowLevel)
{
    Logger logger{LogLevel::Warning};
    const auto sink = std::make_shared<MemorySink>();
    logger.add_sink(sink);

    logger.write(LogLevel::Info, "filtered");
    logger.write(LogLevel::Warning, "kept");
    logger.write(LogLevel::Error, "kept too");

    ASSERT_EQ(sink->records().size(), 2U);
    EXPECT_EQ(sink->records().at(0).message, "kept");
    EXPECT_EQ(sink->records().at(1).message, "kept too");
}

TEST(Logger, LevelCanBeChanged)
{
    Logger logger{LogLevel::Error};
    EXPECT_FALSE(logger.is_enabled(LogLevel::Debug));

    logger.set_level(LogLevel::Debug);

    EXPECT_EQ(logger.level(), LogLevel::Debug);
    EXPECT_TRUE(logger.is_enabled(LogLevel::Debug));
    EXPECT_FALSE(logger.is_enabled(LogLevel::Trace));
}

TEST(Logger, OffDisablesEverything)
{
    Logger logger{LogLevel::Off};
    const auto sink = std::make_shared<MemorySink>();
    logger.add_sink(sink);

    logger.write(LogLevel::Critical, "not delivered");

    EXPECT_FALSE(logger.is_enabled(LogLevel::Critical));
    EXPECT_TRUE(sink->records().empty());
}

TEST(Logger, OffIsNotAMessageLevel)
{
    const Logger logger{LogLevel::Trace};
    EXPECT_FALSE(logger.is_enabled(LogLevel::Off));
}

TEST(Logger, RecordsCallerLocation)
{
    Logger logger;
    const auto sink = std::make_shared<MemorySink>();
    logger.add_sink(sink);

    const unsigned expected_line = std::source_location::current().line() + 1;
    logger.write(LogLevel::Info, "here");

    ASSERT_EQ(sink->records().size(), 1U);
    EXPECT_EQ(sink->records().at(0).line, expected_line);
}

TEST(Logger, DeliversToEverySink)
{
    Logger logger;
    const auto first = std::make_shared<MemorySink>();
    const auto second = std::make_shared<MemorySink>();
    logger.add_sink(first);
    logger.add_sink(second);

    logger.write(LogLevel::Info, "both");

    EXPECT_EQ(first->records().size(), 1U);
    EXPECT_EQ(second->records().size(), 1U);
}

TEST(Logger, FailingSinkDoesNotStopOtherSinks)
{
    Logger logger;
    const auto sink = std::make_shared<MemorySink>();
    logger.add_sink(std::make_shared<ThrowingSink>());
    logger.add_sink(sink);

    logger.write(LogLevel::Error, "still delivered");

    EXPECT_EQ(sink->records().size(), 1U);
    EXPECT_EQ(logger.dropped_count(), 1U);
}

TEST(Logger, ConcurrentWritesAreAllDelivered)
{
    constexpr int kThreads = 4;
    constexpr int kWritesPerThread = 250;

    Logger logger;
    const auto sink = std::make_shared<MemorySink>();
    logger.add_sink(sink);

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int index = 0; index < kThreads; ++index)
    {
        threads.emplace_back(
            [&logger]
            {
                for (int write = 0; write < kWritesPerThread; ++write)
                {
                    logger.write(LogLevel::Info, "message");
                }
            }
        );
    }
    for (auto& thread : threads)
    {
        thread.join();
    }

    EXPECT_EQ(
        sink->records().size(),
        static_cast<std::size_t>(kThreads * kWritesPerThread)
    );
}

TEST(LoggerMacro, FormatsMessageWithStdFormat)
{
    Logger logger;
    const auto sink = std::make_shared<MemorySink>();
    logger.add_sink(sink);

    RS_LOG(logger, Info, "servo {} at {:.1f} degrees", 3, 45.25);

    ASSERT_EQ(sink->records().size(), 1U);
    EXPECT_EQ(sink->records().at(0).level, LogLevel::Info);
    EXPECT_EQ(sink->records().at(0).message, "servo 3 at 45.2 degrees");
}

TEST(LoggerMacro, RecordsLineOfMacroCall)
{
    Logger logger;
    const auto sink = std::make_shared<MemorySink>();
    logger.add_sink(sink);

    const unsigned expected_line = std::source_location::current().line() + 1;
    RS_LOG(logger, Warning, "here");

    ASSERT_EQ(sink->records().size(), 1U);
    EXPECT_EQ(sink->records().at(0).line, expected_line);
}

TEST(LoggerMacro, FilteredLevelDoesNotEvaluateArguments)
{
    Logger logger{LogLevel::Warning};
    int evaluations = 0;
    const auto evaluate = [&evaluations] { return ++evaluations; };

    RS_LOG(logger, Debug, "value {}", evaluate());
    EXPECT_EQ(evaluations, 0);

    RS_LOG(logger, Error, "value {}", evaluate());
    EXPECT_EQ(evaluations, 1);
}

TEST(LoggerMacro, DefaultLoggerIsOneInstance)
{
    EXPECT_EQ(&default_logger(), &default_logger());
}

TEST(LoggerDeathTest, NullSinkIsAProgrammerError)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    Logger logger;
    EXPECT_DEATH(logger.add_sink(nullptr), "sink must not be null");
}

}  // namespace
}  // namespace robot_studio::base
