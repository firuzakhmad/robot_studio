#ifndef ROBOT_STUDIO_BASE_UNIQUE_HANDLE_HPP
#define ROBOT_STUDIO_BASE_UNIQUE_HANDLE_HPP

#include <robot_studio/base/assert.hpp>

#include <concepts>
#include <utility>

namespace robot_studio::base
{

/**
 * @brief Requirement for Traits parameter of UniqueHandle:
 * @code
 * struct FileDescriptorTraits
 * {
 *     using Handle = int;
 *     static constexpr Handle invalid() noexcept { return -1; }
 *     static void close(Handle handle) noexcept { ::close(handle); }
 * };
 * @endcode
 */
template <typename Traits>
concept HandleTraits = std::equality_comparable<typename Traits::Handle> &&
                       requires(Traits::Handle handle) {
                           {
                               Traits::invalid()
                           } noexcept -> std::same_as<typename Traits::Handle>;
                           { Traits::close(handle) } noexcept;
                       };

/**
 * @brief Sole owner of an OS or library handle
 * (file descriptor, Win32 HANDLE, OpenGL id, ...).
 * Closes the handle exactly once, in its destructor or when reset.
 * Movable, not copyable: ownership can be transferred, never shared.
 * Same size as the raw handle.
 */
template <HandleTraits Traits>
class UniqueHandle
{
public:
    using Handle = Traits::Handle;

    UniqueHandle() noexcept = default;

    /**
     * @brief Takes ownership of handle (which may be invalid).
     */
    explicit UniqueHandle(Handle handle) noexcept : m_handle(handle) {}

    ~UniqueHandle() { reset(); }

    UniqueHandle(UniqueHandle&& other) noexcept : m_handle(other.release()) {}

    UniqueHandle& operator=(UniqueHandle&& other) noexcept
    {
        if (this != &other)
        {
            reset(other.release());
        }
        return *this;
    }

    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    /**
     * @note The raw handle, still owned by this object. Do not close it.
     */
    [[nodiscard]] Handle get() const noexcept { return m_handle; }

    [[nodiscard]] bool is_valid() const noexcept
    {
        return m_handle != Traits::invalid();
    }

    explicit operator bool() const noexcept { return is_valid(); }

    /**
     * @note Gives up ownership without closing;
     * the caller becomes responsible for the handle.
     */
    [[nodiscard]] Handle release() noexcept
    {
        return std::exchange(m_handle, Traits::invalid());
    }

    /**
     * @note Closes the current handle (if valid) and
     * takes ownership of handle.
     */
    // NOLINTNEXTLINE(bugprone-exception-escape)
    void reset(Handle handle = Traits::invalid()) noexcept
    {
        RS_ASSERT(
            handle == Traits::invalid() || handle != m_handle,
            "reset() with the handle already owned would close it while still "
            "in use"
        );
        const Handle old = std::exchange(m_handle, handle);
        if (old != Traits::invalid())
        {
            Traits::close(old);
        }
    }

private:
    Handle m_handle = Traits::invalid();
};

}  // namespace robot_studio::base

#endif  // ROBOT_STUDIO_BASE_UNIQUE_HANDLE_HPP
