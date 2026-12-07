#pragma once

#include "utils/traits.hpp"

#include <algorithm>
#include <cassert>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

template <typename T>
class optional;

namespace opt {
    template <typename T, typename... Args>
    [[nodiscard]]
    auto create(Args&&... args) noexcept -> optional<T>
    {
        return optional<T>::create(std::forward<Args>(args)...); //
    }

    template <typename T>
    [[nodiscard]]
    auto take(T& data) noexcept -> optional<T>
    {
        return optional<T>{ std::move(data) }; //
    }

    template <typename T>
    [[nodiscard]]
    auto as_ref(T& elm) noexcept -> optional<T&>
    {
        return optional<T&>{ elm }; //
    }

    template <typename T>
    [[nodiscard]]
    auto as_const_ref(T& elm) noexcept -> optional<T const&>
    {
        return optional<T const&>{ elm }; //
    }
}

template <typename T>
class optional
{
public:
    using value_type     = std::optional<T>::value_type;
    using iterator       = std::optional<T>::iterator;
    using const_iterator = std::optional<T>::const_iterator;

    optional() noexcept
        requires(std::is_nothrow_destructible_v<T>)
        : m_data(std::nullopt)
    {
    }

    explicit optional(T& elm) noexcept
        requires(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_destructible_v<T>)
        : m_data(std::move(elm))
    {
    }

    explicit optional(T&& elm) noexcept
        requires(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_destructible_v<T>)
        : m_data(std::move(elm))
    {
    }

    explicit optional(const T& elm) noexcept
        requires(std::is_nothrow_copy_constructible_v<T> && std::is_nothrow_destructible_v<T>)
        : m_data(elm)
    {
    }

    template <typename... Args>
        requires(std::is_nothrow_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create(Args&&... args) noexcept -> optional
    {
        return optional{ std::forward<Args>(args)... }; //
    }

    template <typename... Args>
        requires(is_only_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create(Args&&... args) noexcept -> optional
    {
        return optional{ T::create(std::forward<Args>(args)...) }; //
    }

    template <typename... Args>
        requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create_or_throw(Args&&... args)
        noexcept(std::is_nothrow_constructible_v<T, Args...>) -> optional
    {
        return optional{ std::forward<Args>(args)... }; //
    }

    template <typename... Args>
        requires(std::is_nothrow_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    auto emplace(Args&&... args) noexcept -> T&
    {
        return m_data.emplace(std::forward<Args>(args)...); //
    }

    template <typename... Args>
        requires(is_only_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    auto emplace(Args&&... args) noexcept -> T&
    {
        return m_data.emplace(T::create(std::forward<Args>(args)...)); //
    }

    template <typename... Args>
        requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    auto emplace_or_throw(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
        -> T&
    {
        return m_data.emplace(std::forward<Args>(args)...); //
    }

    void reset() noexcept { m_data.reset(); }

    [[nodiscard]] explicit operator bool() const noexcept { return m_data.has_value(); }

    [[nodiscard]] auto has_value() const noexcept -> bool { return m_data.has_value(); }

    [[nodiscard]] auto is_empty() const noexcept -> bool { return !m_data.has_value(); }

    [[nodiscard]] auto begin(this auto&& self) noexcept { return self.m_data.begin(); }

    [[nodiscard]] auto end(this auto&& self) noexcept { return self.m_data.end(); }

    [[nodiscard]]
    auto operator*() & noexcept -> T&
    {
        assert(has_value());
        return *m_data;
    }

    [[nodiscard]]
    auto operator*() const& noexcept -> T const&
    {
        assert(has_value());
        return *m_data;
    }

    [[nodiscard]]
    auto operator*() && noexcept -> T&&
    {
        assert(has_value());
        return std::move(*m_data);
    }

    [[nodiscard]]
    auto operator*() const&& noexcept -> T const&&
    {
        assert(has_value());
        return std::move(*m_data);
    }

    [[nodiscard]]
    auto operator->() & noexcept
    {
        assert(has_value());
        if constexpr (requires { m_data->operator->(); }) {
            return m_data->operator->();
        } else {
            return std::addressof(*m_data);
        }
    }

    [[nodiscard]]
    auto operator->() const& noexcept
    {
        assert(has_value());
        if constexpr (requires { m_data->operator->(); }) {
            return m_data->operator->();
        } else {
            return std::addressof(*m_data);
        }
    }

    auto operator->() && noexcept      = delete;
    auto operator->() const&& noexcept = delete;

    [[nodiscard]]
    auto value() & noexcept -> T&
    {
        assert(has_value());
        return *m_data;
    }

    [[nodiscard]]
    auto value() const& noexcept -> T const&
    {
        assert(has_value());
        return *m_data;
    }

    [[nodiscard]]
    auto value() && noexcept -> T&&
    {
        assert(has_value());
        return std::move(*m_data);
    }

    [[nodiscard]]
    auto value() const&& noexcept -> T const&&
    {
        assert(has_value());
        return std::move(*m_data);
    }

    /**
     * @brief Performs chained unwraping if T also has unwrap otherwise returns `T&`
     * @warning unchecked
     * @return decltype(auto)
     * @note Because of decltype(auto) type deduction, if `T::unwrap()` returns an r-value the
     * return type of this function also becomes an r-value which weakens the invariant. To prevent
     * this an explict static_cast to l-value can be performed which will prevent compilation if
     * T::unwrap() returns r-value.
     * @todo A version with a stronger invariant that returns
     * `static_cast<decltype(m_data_ptr->unwrap())&>(m_data_ptr->unwrap())`
     */
    [[nodiscard]]
    auto unwrap() & noexcept -> decltype(auto)
    {
        assert(has_value());
        if constexpr (requires { m_data->unwrap(); }) {
            return m_data->unwrap();
        } else {
            return (*m_data);
        }
    }

    /**
     * @brief Performs chained unwraping if T also has unwrap otherwise returns `T const&`
     * @warning unchecked
     * @return decltype(auto)
     * @todo An explicit const version of this function unwrap_const()
     */
    [[nodiscard]]
    auto unwrap() const& noexcept -> decltype(auto)
    {
        assert(has_value());
        if constexpr (requires { m_data->unwrap(); }) {
            return m_data->unwrap();
        } else {
            return (*m_data);
        }
    }

    auto unwrap() &&      = delete;
    auto unwrap() const&& = delete;

    [[nodiscard]]
    auto as_ref() & noexcept -> optional<T&>
    {
        if (is_empty()) { return optional<T&>{}; }
        return optional<T&>{ *m_data };
    }

    [[nodiscard]]
    auto as_ref() const& noexcept -> optional<T const&>
    {
        if (is_empty()) { return optional<T const&>{}; }
        return optional<T const&>{ *m_data };
    }

    auto as_ref() &&      = delete;
    auto as_ref() const&& = delete;

    [[nodiscard]] auto as_const_ref() const& noexcept -> optional<T const&> { return as_ref(); }

    auto as_const_ref() &&      = delete;
    auto as_const_ref() const&& = delete;

    /**
     * @brief If not empty, performs chained unwraping if T also has unwrap and wraps it around
     * optional, otherwise returns optional<T&> (`optional<T const&>` if const).
     *
     * @return `optional<decltype(self.unwrap())>` or `optional<T&>` (`optional<T const&>` if const)
     * @note
     * Unlike unwrap(), this function fails if T::unwrap returns an r-value.
     * The return type can be changed to `optional<decltype(self.unwrap())>` eleminating the call to
     * `opt::as_ref` and replacing it with `optional{ self.unwrap() }`. However this will make the
     * as_deref function to not return optional over reference if unwrap() results in rvalue, which
     * weakens the invariant.
     */
    [[nodiscard]]
    auto as_deref(this auto&& self) noexcept
    {
        if (self.is_empty()) { return optional<decltype(self.unwrap())>{}; }
        return opt::as_ref(self.unwrap());
    }

    auto as_deref() &&      = delete;
    auto as_deref() const&& = delete;

    [[nodiscard]] auto as_const_deref() const& noexcept { return as_deref(); }

    auto as_const_deref() &&      = delete;
    auto as_const_deref() const&& = delete;

    auto eject() noexcept -> optional<T>
    {
        if (is_empty()) { return optional<T>{}; }
        auto data = optional{ std::move(*m_data) };
        m_data.reset();
        return data;
    }

private:
    template <typename... Args>
        requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    explicit optional(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
        : m_data(std::in_place, std::forward<Args>(args)...)
    {
    }

    std::optional<T> m_data;
};

template <typename T>
optional(T&) -> optional<T>;

template <typename T>
optional(T&&) -> optional<T>;

template <typename T>
class optional<T&>
{
    template <typename U>
    friend class optional;

public:
    using value_type = T;
    using iterator   = T*;

    optional() noexcept
        : m_data_ptr(nullptr)
    {
    }

    explicit optional(T& data) noexcept
        : m_data_ptr(std::addressof(data))
    {
    }

    optional(T&& data) noexcept = delete;

    template <typename U>
        requires(std::is_nothrow_constructible_v<T&, U&>)
    explicit(!std::is_convertible_v<U&, T&>) optional(const optional<U&>& data) noexcept
        : m_data_ptr(data.m_data_ptr)
    {
    }

    auto emplace(T& data) noexcept -> T& { return *(m_data_ptr = std::addressof(data)); }

    void reset() & noexcept { m_data_ptr = nullptr; }

    [[nodiscard]] explicit operator bool() const noexcept { return m_data_ptr != nullptr; }

    [[nodiscard]] auto has_value() const noexcept -> bool { return m_data_ptr != nullptr; }

    [[nodiscard]] auto is_empty() const noexcept -> bool { return m_data_ptr == nullptr; }

    [[nodiscard]]
    auto begin() const noexcept
    {
        return has_value() ? std::addressof(*m_data_ptr) : nullptr; //
    }

    [[nodiscard]] auto end() const noexcept { return begin() + has_value(); }

    [[nodiscard]]
    auto operator*() const noexcept -> T&
    {
        assert(has_value());
        return *m_data_ptr;
    }

    [[nodiscard]]
    auto operator->() const noexcept
    {
        assert(has_value());
        if constexpr (requires { m_data_ptr->operator->(); }) {
            return m_data_ptr->operator->();
        } else {
            return m_data_ptr;
        }
    }

    [[nodiscard]]
    auto value() const noexcept -> T&
    {
        assert(has_value());
        return *m_data_ptr;
    }

    [[nodiscard]]
    auto unwrap() const noexcept -> decltype(auto)
    {
        assert(has_value());
        if constexpr (requires { m_data_ptr->unwrap(); }) {
            return m_data_ptr->unwrap();
        } else {
            return *m_data_ptr;
        }
    }

    [[nodiscard]]
    auto as_deref() const noexcept
    {
        if (is_empty()) { return optional<decltype(unwrap())>{}; }
        return opt::as_ref(unwrap());
    }

    [[nodiscard]] auto as_const_deref() const& noexcept { return as_deref(); }

private:
    T* m_data_ptr;
};
