#pragma once

#include "memory/unique_handle.hpp"
#include "utils/optional.hpp"
#include "utils/traits.hpp"

#include <type_traits>
#include <utility>

/*
 *      Assumptions
 *      1. T is nothrow destructible and nothrow move constructible
 *      2. T is a compairable type
 *      3. inplace construction might not be useful as insertion requires compairing the
 *         constructed objects
 */
class bst
{
private:
    template <typename T>
    class node;

public:
    template <typename T>
    class storage;
};

template <typename T>
class bst::node
{
public:
    template <typename... Args>
    [[nodiscard]]
    static auto create(Args&&... args) noexcept -> node
    {
        return node{ std::forward<Args>(args)... }; //
    }

    auto data() & noexcept -> T& { return m_data; }
    auto data() const& noexcept -> T const& { return m_data; }

    auto data() && noexcept -> T { return std::move(m_data); }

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
    using ref_node  = optional<node<T>&>;
    using cref_node = optional<node<T> const&>;
    using root_type = optional<unique_handle<node<T>>>;

    storage() noexcept = default;

    template <typename... Args>
    static auto create(Args&&... args) noexcept -> storage
    {
        return storage{ std::forward<Args>(args)... }; //
    }

    auto root_ref() noexcept -> ref_node { return m_root.as_deref(); }
    auto root_ref() const noexcept -> cref_node { return m_root.as_deref(); }

    auto insert(T data) noexcept -> optional<T&>
    {
        if (m_root.is_empty()) { return opt::as_ref(m_root.emplace(std::move(data)).data()); }
        return {};
    }

    auto insert(ref_node root, T data) noexcept -> optional<T&>
    {
        if (data < root->data()) // go left
        {
            if (root->has_left()) { return insert(root->left_ref(), std::move(data)); }
            return root->emplace_left(std::move(data));
        }
        if (data > root->data()) // go right
        {
            if (root->has_right()) { return insert(root->right_ref(), std::move(data)); }
            return root->emplace_right(std::move(data));
        }
        return {};
    }

private:
    template <typename... Args>
    explicit storage(Args&&... args) noexcept
        : m_root(root_type::create(std::forward<Args>(args)...))
    {
    }

    root_type m_root;
};