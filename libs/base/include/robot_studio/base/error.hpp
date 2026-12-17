#ifndef ROBOT_STUDIO_BASE_ERROR_HPP
#define ROBOT_STUDIO_BASE_ERROR_HPP

#include <cstdint>
#include <string>
#include <string_view>

namespace robot_studio::base
{

enum class ErrorCode : std::uint8_t
{
    InvalidArgument,  // Input or configuration is malformed or out of range.
    NotFound,         // A file, device, topic or named item does not exist.
    Io,               // Reading from or writing to a file or device failed.
    Timeout,          // An operation did not complete in time.
    Unsupported,      // Valid request, but not supported yet.
};

[[nodiscard]] constexpr std::string_view to_string(ErrorCode code) noexcept
{
    switch (code)
    {
        case ErrorCode::InvalidArgument:
            return "invalid argument";
        case ErrorCode::NotFound:
            return "not found";
        case ErrorCode::Io:
            return "I/O error";
        case ErrorCode::Timeout:
            return "timeout";
        case ErrorCode::Unsupported:
            return "unsupported";
    }
    return "unknown error";
}

struct Error
{
    ErrorCode code = ErrorCode::InvalidArgument;
    std::string message;

    friend bool operator==(const Error&, const Error&) = default;
};

}  // namespace robot_studio::base

#endif  // ROBOT_STUDIO_BASE_ERROR_HPP
