#include <robot_studio/base/logger.hpp>

#include "robot_studio/base/assert.hpp"
#include "robot_studio/base/log_sink.hpp"

#include <chrono>
#include <cstdlib>
#include <memory>
#include <mutex>

namespace robot_studio::base
{
Logger::Logger(LogLevel level) noexcept : m_level(level) {}

void Logger::add_sink(const std::shared_ptr<LogSink>& sink)
{
    RS_VERIFY(sink != nullptr, "Logger::add_sink: sink must not be null");

    const std::scoped_lock lock{m_mutex};
    m_sinks.push_back(sink);
}

void Logger::set_level(LogLevel level) noexcept
{
    m_level.store(level);
}

LogLevel Logger::level() const noexcept
{
    return m_level.load();
}

bool Logger::is_enabled(LogLevel level) const noexcept
{
    const LogLevel current = m_level.load();

    return current != LogLevel::Off && level != LogLevel::Off &&
           level >= current;
}

std::uint64_t Logger::dropped_count() const noexcept
{
    return m_dropped.load();
}

void Logger::write(
    LogLevel level,
    std::string_view message,
    const std::source_location& location
) noexcept
{
    if (!is_enabled(level))
    {
        return;
    }

    const LogRecord record{
        .level = level,
        .time = std::chrono::system_clock::now(),
        .message = message,
        .location = location,
    };

    try
    {
        const std::scoped_lock lock{m_mutex};

        for (const auto& sink : m_sinks)
        {
            try
            {
                sink->write(record);
            }
            catch (...)
            {
                ++m_dropped;
            }
        }
    }
    catch (...)
    {
        ++m_dropped;
    }
}

Logger& default_logger()
{
    static auto* const instance = new Logger{};
    return *instance;
}

}  // namespace robot_studio::base
