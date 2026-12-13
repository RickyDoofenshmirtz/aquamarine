#pragma once

#include "bst.hpp"
#include "inplace_memory/inplace_queue.hpp"
#include "memory/unique_handle.hpp"
#include "utils/optional.hpp"

#include <vector>

namespace bst {
    using T = int;
    class int_storage;
}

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