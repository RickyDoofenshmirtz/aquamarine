#pragma once

#include "memory/unique_handle.hpp"
#include "utils/optional.hpp"
#include "utils/traits.hpp"

#include <type_traits>
#include <utility>

namespace bst {
    template <typename T>
    class node;

    template <typename T>
    class storage;
}

template <typename T>
class bst::node
{
public:
    template <typename... Args>
    static auto create(Args&&... args) noexcept -> node
    {
        return node{ std::forward<Args>(args)... }; //
    }

    auto data() noexcept -> T& { return m_data; }
    auto data() const noexcept -> T const& { return m_data; }

    auto has_left() const noexcept -> bool { return m_left.has_value(); }
    auto has_right() const noexcept -> bool { return m_right.has_value(); }

    auto left_ref() noexcept -> optional<node&> { return m_left.as_deref(); }
    auto left_ref() const noexcept -> optional<node const&> { return m_left.as_deref(); }

    auto right_ref() noexcept -> optional<node&> { return m_right.as_deref(); }
    auto right_ref() const noexcept -> optional<node const&> { return m_right.as_deref(); }

    template <typename... Args>
    auto emplace_left(Args&&... args) noexcept -> T&
    {
        return m_left.emplace(std::forward<Args>(args)...).data(); //
    }

    template <typename... Args>
    auto emplace_right(Args&&... args) noexcept -> T&
    {
        return m_right.emplace(std::forward<Args>(args)...).data(); //
    }

    auto detach_left() noexcept -> optional<unique_handle<node>> { return m_left.eject(); }
    auto detach_right() noexcept -> optional<unique_handle<node>> { return m_right.eject(); }

private:
    template <typename... Args>
        requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    explicit node(Args... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
        : m_data(std::forward<Args>(args)...)
    {
    }

    template <typename... Args>
        requires(is_only_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    explicit node(Args&&... args) noexcept
        : m_data(T::create(std::forward<Args>(args)...))
    {
    }

    T m_data;
    optional<unique_handle<node>> m_left;
    optional<unique_handle<node>> m_right;
};

template <typename T>
class bst::storage
{
public:
    using node_type    = node<T>;
    using node_ref     = optional<node_type&>;
    using cnode_ref    = optional<node_type const&>;
    using storage_type = optional<unique_handle<node<T>>>;

    template <typename... Args>
    static auto create(Args&&... args) noexcept -> storage
    {
        return storage{ std::forward<Args>(args)... }; //
    }

private:
    storage() = default;

    template <typename... Args>
    explicit storage(Args&&... args) noexcept
        : m_root(storage_type::create(std::forward<Args>(args)...))
    {
    }

    storage_type m_root;
};