#ifndef ROBOT_STUDIO_BASE_LOG_SINK_HPP
#define ROBOT_STUDIO_BASE_LOG_SINK_HPP

#include <chrono>
#include <cstdint>
#include <source_location>
#include <string_view>

namespace robot_studio::base
{

enum class LogLevel : std::uint8_t
{
    Trace,
    Debug,
    Info,
    Warning,
    Error,
    Critical,
    Off,
};

[[nodiscard]] constexpr std::string_view to_string(LogLevel level)
{
    switch (level)
    {
        case LogLevel::Trace:
            return "trace";
        case LogLevel::Debug:
            return "debug";
        case LogLevel::Info:
            return "info";
        case LogLevel::Warning:
            return "warning";
        case LogLevel::Error:
            return "error";
        case LogLevel::Critical:
            return "critical";
        case LogLevel::Off:
            return "off";
    }
    return "unknown";
}

/**
 * @brief One log message. The message view is only valid during
 * LogSink::write().
 */
struct LogRecord
{
    LogLevel level = LogLevel::Info;
    std::chrono::system_clock::time_point time;
    std::string_view message;
    std::source_location location;
};

/**
 * @brief Destination for log records.
 *
 * The Logger calls write() for one record at a time, so implementations do not
 * need their own locking. write() may throw; the Logger catches the exception.
 */
class LogSink
{
public:
    LogSink() = default;
    virtual ~LogSink() = default;

    LogSink(const LogSink&) = delete;
    LogSink& operator=(const LogSink&) = delete;
    LogSink(LogSink&&) = delete;
    LogSink& operator=(LogSink&&) = delete;

    virtual void write(const LogRecord& record) = 0;
};

}  // namespace robot_studio::base

#endif  // ROBOT_STUDIO_BASE_LOG_SINK_HPP
