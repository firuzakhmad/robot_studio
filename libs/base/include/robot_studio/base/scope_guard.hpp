#ifndef ROBOT_STUDIO_BASE_SCOPE_GUARD_HPP
#define ROBOT_STUDIO_BASE_SCOPE_GUARD_HPP

#include <type_traits>
#include <utility>

namespace robot_studio::base
{

/**
 * @brief Runs a callback when the guard goes out of scope,
 * however the scope is left: normal return, early return,
 * or exceoption. Call dismiss() to cancel it,
 * once an operation has fully succeeded and its callback
 * is no longer needed.
 *
 * @note The callback must be noexcept.
 *
 * @example
 * 		auto guard = ScopeGuard{[&]() noexcept { port.close(); }};
 *
 */
template <typename Callback>
class ScopeGuard
{
    static_assert(
        std::is_nothrow_invocable_v<Callback&>,
        "ScopeGuard callback must be noexcept: write [&]() noexcept { ... }"
    );

public:
    [[nodiscard]]
    explicit ScopeGuard(
        Callback callback
    ) noexcept(std::is_nothrow_move_constructible_v<Callback>)
        : m_callback{std::move(callback)}
    {
    }

    ~ScopeGuard()
    {
        if (m_active)
        {
            m_callback();
        }
    }

    ScopeGuard(const ScopeGuard&) = delete;
    ScopeGuard& operator=(const ScopeGuard&) = delete;
    ScopeGuard(ScopeGuard&&) = delete;
    ScopeGuard& operator=(ScopeGuard&&) = delete;

    // Cancels the callback, therefore, the destructor will do nothing.
    void dismiss() noexcept { m_active = false; }

private:
    Callback m_callback;
    bool m_active{true};
};

}  // namespace robot_studio::base

#endif  // ROBOT_STUDIO_BASE_SCOPE_GUARD_HPP
