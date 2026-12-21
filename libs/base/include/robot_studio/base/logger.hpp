#ifndef ROBOT_STUDIO_BASE_LOGGER_HPP
#define ROBOT_STUDIO_BASE_LOGGER_HPP

#include <robot_studio/base/log_sink.hpp>

#include <__format/format_functions.h>

#include <atomic>
#include <cstdint>
#include <format>
#include <memory>
#include <mutex>
#include <source_location>
#include <string_view>
#include <utility>
#include <vector>

namespace robot_studio::base
{

class Logger final
{
public:
    explicit Logger(LogLevel level = LogLevel::Info) noexcept;
    ~Logger() = default;

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

    /**
     * @brief Registers a sink. Passing a nullptr is a programmer error.
     */
    void add_sink(const std::shared_ptr<LogSink>& sink);

    void set_level(LogLevel leve) noexcept;

    [[nodiscard]] LogLevel level() const noexcept;
    [[nodiscard]] bool is_enabled(LogLevel level) const noexcept;
    [[nodiscard]] std::uint64_t dropped_count() const noexcept;
    /**
     * @brief Delivers a record to every sink. Never throws: a failing sink
     * losses the record and remaining sinks still receive it.
     */
    void write(
        LogLevel level,
        std::string_view message,
        const std::source_location& location = std::source_location::current()
    ) noexcept;

    template <typename... Args>
    void log(
        LogLevel level,
        const std::source_location& location,
        std::format_string<Args...> format,
        Args&&... args
    ) noexcept
    {
        if (!is_enabled(level))
        {
            return;
        }

        try
        {
            write(
                level,
                std::format(format, std::forward<Args>(args)...),
                location
            );
        }
        catch (...)
        {
            ++m_dropped;
        }
    }

private:
    std::atomic<LogLevel> m_level;
    std::atomic<std::uint64_t> m_dropped{0};
    std::mutex m_mutex;
    std::vector<std::shared_ptr<LogSink>> m_sinks;
};

[[nodiscard]] Logger& default_logger();

}  // namespace robot_studio::base

#ifndef RS_LOG_MIN_LEVEL
#define RS_LOG_MIN_LEVEL Trace
#endif

#define RS_LOG(logger, level, ...)                                          \
    do                                                                      \
    {                                                                       \
        if constexpr (                                                      \
            ::robot_studio::base::LogLevel::level >=                        \
            ::robot_studio::base::LogLevel::RS_LOG_MIN_LEVEL                \
        )                                                                   \
        {                                                                   \
            if ((logger).is_enabled(::robot_studio::base::LogLevel::level)) \
            {                                                               \
                (logger).log(                                               \
                    ::robot_studio::base::LogLevel::level,                  \
                    ::std::source_location::current(),                      \
                    __VA_ARGS__                                             \
                );                                                          \
            }                                                               \
        }                                                                   \
    } while (false)

#define RS_LOG_TRACE(...) \
    RS_LOG(::robot_studio::base::default_logger(), Trace, __VA_ARGS__)
#define RS_LOG_DEBUG(...) \
    RS_LOG(::robot_studio::base::default_logger(), Debug, __VA_ARGS__)
#define RS_LOG_INFO(...) \
    RS_LOG(::robot_studio::base::default_logger(), Info, __VA_ARGS__)
#define RS_LOG_WARNING(...) \
    RS_LOG(::robot_studio::base::default_logger(), Warning, __VA_ARGS__)
#define RS_LOG_ERROR(...) \
    RS_LOG(::robot_studio::base::default_logger(), Error, __VA_ARGS__)
#define RS_LOG_CRITICAL(...) \
    RS_LOG(::robot_studio::base::default_logger(), Critical, __VA_ARGS__)

#endif  // ROBOT_STUDIO_BASE_LOGGER_HPP
