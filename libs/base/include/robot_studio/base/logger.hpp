#ifndef ROBOT_STUDIO_BASE_LOGGER_HPP
#define ROBOT_STUDIO_BASE_LOGGER_HPP

#include <robot_studio/base/log_sink.hpp>

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <source_location>
#include <string_view>
#include <vector>

namespace robot_studio::base
{

class Logger final
{
public:
    explicit Logger(LogLevel level = LogLevel::Info) noexcept;
    ~Logger() = default;

    Logger(const Logger&) = delete;
    Logger& operator=(Logger&) = delete;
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

private:
    std::atomic<LogLevel> m_level;
    std::atomic<std::uint64_t> m_dropped{0};
    std::mutex m_mutex;
    std::vector<std::shared_ptr<LogSink>> m_sinks;
};

}  // namespace robot_studio::base

#endif  // ROBOT_STUDIO_BASE_LOGGER_HPP
