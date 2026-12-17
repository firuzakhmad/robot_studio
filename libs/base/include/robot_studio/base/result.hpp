#ifndef ROBOT_STUDIO_BASE_RESULT_HPP
#define ROBOT_STUDIO_BASE_RESULT_HPP

#include <robot_studio/base/assert.hpp>
#include <robot_studio/base/error.hpp>

#include <cstddef>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>

namespace robot_studio::base
{

/**
 * @brief Wraps an error so that t can be returned from a function
 * returning Result:
 * 		return Unexpected{
 * 			Error{
 * 				.code = ErrorCode::NotFound,
 * 				.message = "no port"
 * 			}
 * 		};
 */
template <typename E>
class Unexpected
{
public:
    explicit Unexpected(
        E error
    ) noexcept(std::is_nothrow_move_constructible_v<E>)
        : m_error{std::move(error)}
    {
    }

    [[nodiscard]] const E& error() const& noexcept { return m_error; }
    [[nodiscard]] const E&& error() && noexcept { return std::move(m_error); }

private:
    E m_error;
};

template <typename T, typename E = Error>
class [[nodiscard]] Result
{
    static_assert(!std::is_reference_v<T>, "Result cannot hold a referece");
    static_assert(!std::is_void_v<T>, "Result needs an error type");

public:
    using ValueType = T;
    using ErrorType = E;

    explicit(false) Result(T value)
        : m_storage{std::in_place_index<kValueIndex>, std::move(value)}
    {
    }

    explicit(false) Result(Unexpected<E> error)
        : m_storage{std::in_place_index<kErrorIndex>, std::move(error).error()}
    {
    }

    [[nodiscard]] bool has_value() const noexcept
    {
        return m_storage.index() == kValueIndex;
    }
    explicit operator bool() const noexcept { return has_value(); }

    [[nodiscard]] T& value() &
    {
        verify_has_value();
        return std::get<kValueIndex>(m_storage);
    }

    [[nodiscard]] const T& value() const&
    {
        verify_has_value();
        return std::get<kValueIndex>(m_storage);
    }

    [[nodiscard]] T value() &&
    {
        verify_has_value();
        return std::move(std::get<kValueIndex>(m_storage));
    }

    [[nodiscard]] T& operator*() & { return value(); }
    [[nodiscard]] const T& operator*() const& { return value(); }
    [[nodiscard]] T* operator->() { return &value(); }
    [[nodiscard]] const T* operator->() const { return &value(); }

    // The value, or fallback if this holds an error.
    template <typename U>
    [[nodiscard]] T value_or(U&& fallback) const&
    {
        return has_value() ? std::get<kValueIndex>(m_storage)
                           : static_cast<T>(std::forward<U>(fallback));
    }

    [[nodiscard]] const E& error() const&
    {
        RS_VERIFY(!has_value(), "Result::error() called on a value");
        return std::get<kErrorIndex>(m_storage);
    }
    [[nodiscard]] E error() &&
    {
        RS_VERIFY(!has_value(), "Result::error() called on a value");
        return std::move(std::get<kErrorIndex>(m_storage));
    }

private:
    static constexpr std::size_t kValueIndex = 0;
    static constexpr std::size_t kErrorIndex = 1;

    void verify_has_value() const
    {
        RS_VERIFY(has_value(), "Result::value() called on an error");
    }

    std::variant<T, E> m_storage;
};

/**
 * @brief Result of an operation that produces no value: success, or an error.
 * @example
 * 		Status open_port();   ...   return {};   // success
 */
template <typename E>
class [[nodiscard]] Result<void, E>
{
public:
    using ValueType = void;
    using ErrorType = E;

    // Success.
    Result() noexcept = default;

    // Failure.
    explicit(false) Result(Unexpected<E> error)
        : m_error(std::move(error).error())
    {
    }

    [[nodiscard]] bool has_value() const noexcept
    {
        return !m_error.has_value();
    }
    explicit operator bool() const noexcept { return has_value(); }

    void value() const
    {
        RS_VERIFY(has_value(), "Result::value() called on an error");
    }

    [[nodiscard]] const E& error() const&
    {
        RS_VERIFY(m_error.has_value(), "Result::error() called on a success");
        return *m_error;
    }
    [[nodiscard]] E error() &&
    {
        RS_VERIFY(m_error.has_value(), "Result::error() called on a success");
        return std::move(*m_error);
    }

private:
    std::optional<E> m_error;
};

// Shorthand for operations that return no value.
using Status = Result<void, Error>;

}  // namespace robot_studio::base

#endif  // ROBOT_STUDIO_BASE_RESULT_HPP
