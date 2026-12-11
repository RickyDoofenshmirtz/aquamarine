#pragma once

#include "inplace_memory/inplace_queue.hpp"
#include "memory/unique_handle.hpp"
#include "utils/optional.hpp"

#include <type_traits>
#include <utility>
#include <vector>

namespace bst {
    template <typename T>
    class node;

    class int_storage;

    template <typename T>
    class storage;
}

template <typename T>
class bst::node
{
public:
    template <typename... Args>
        requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    explicit node(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
        : m_data(std::forward<Args>(args)...)
    {
    }

    template <typename... Args>
    static auto create(Args&&... args) noexcept -> node
    {
        return node{ T::create(std::forward<Args>(args)...) }; //
    }

    template <typename... Args>
    static auto create_or_throw(Args&&... args) noexcept -> node
    {
        return node{ T::create(std::forward<Args>(args)...) }; //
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
    // requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    auto emplace_left(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>) -> T&
    {
        return m_left.emplace(std::forward<Args>(args)...).data(); //
    }

    template <typename... Args>
    // requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    auto emplace_right(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>) -> T&
    {
        return m_right.emplace(std::forward<Args>(args)...).data(); //
    }

    auto detach_left() noexcept -> optional<unique_handle<node>> { return m_left.eject(); }
    auto detach_right() noexcept -> optional<unique_handle<node>> { return m_right.eject(); }

private:
    T m_data;
    optional<unique_handle<node>> m_left;
    optional<unique_handle<node>> m_right;
};

using T = int;

class bst::int_storage
{
    using node_type    = node<T>;
    using node_ref     = optional<node_type&>;
    using cnode_ref    = optional<node_type const&>;
    using storage_type = optional<unique_handle<node<T>>>;

    storage_type m_root;

    int_storage() noexcept = default;

public:
    static auto create(T data) noexcept -> int_storage
    {
        int_storage tree;
        tree.m_root.emplace(data);
        return tree;
    }

    auto insert(T val) noexcept -> optional<T&>
    {
        if (m_root.is_empty()) { return opt::as_ref(m_root.emplace(val).data()); }
        return insert_at(m_root.as_deref(), val);
    }

    // auto remove(T data) noexcept -> optional<T> {}

    auto get_bfs() const noexcept -> std::vector<T>
    {
        std::vector<T> elms;
        auto q = inplace_queue<optional<node_type const&>, 10>::create();
        auto _ = q.push_back(m_root.as_deref());
        while (!q.is_empty()) {
            auto f = q.unchecked_pop_front();
            elms.push_back(f->data());
            if (auto l = f->left_ref()) { q.unchecked_emplace_back(*l); }
            if (auto r = f->right_ref()) { q.unchecked_emplace_back(*r); }
        }
        return elms;
    }

    auto get_dfs() const noexcept -> std::vector<T>
    {
        std::vector<T> elms;
        dfs_rec(m_root.as_deref(), elms);
        return elms;
    }

private:
    auto insert_at(node_ref root, T val) noexcept -> optional<T&>
    {
        if (val < root->data()) {
            if (root->has_left()) { return insert_at(root->left_ref(), val); }
            return opt::as_ref(root->emplace_left(val));
        }
        if (val > root->data()) {
            if (root->has_right()) { return insert_at(root->right_ref(), val); }
            return opt::as_ref(root->emplace_right(val));
        }
        return {};
    }

    void dfs_rec(cnode_ref root, std::vector<T>& elms) const noexcept
    {
        if (root.is_empty()) { return; }
        dfs_rec(root->left_ref(), elms);
        elms.push_back(root->data());
        dfs_rec(root->right_ref(), elms);
    }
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
    // requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    static auto create(Args&&... args) noexcept -> storage
    {
        return storage{ std::forward<Args>(args)... }; //
    }

private:
    storage() = default;

    template <typename... Args>
    // requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    explicit storage(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
        : m_root(storage_type::create_or_throw(std::forward<Args>(args)...))
    {
    }

    // template <typename... Args>
    //     requires(
    //         is_only_creatable<T, Args...> && !std::is_constructible_v<T, Args...> &&
    //         std::is_nothrow_destructible_v<T>)
    // explicit storage(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
    //     : m_root(storage_type::create(std::forward<Args>(args)...))
    // {
    // }

    storage_type m_root;
};