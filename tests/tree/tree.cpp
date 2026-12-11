#include "bst.hpp"
#include "memory/unique_handle.hpp"
#include "utils/optional.hpp"

#include <memory>
#include <print>
#include <utility>

namespace {
    namespace tree {

        template <typename T>
        class node
        {
        public:
            explicit node(T data) noexcept
                : m_data(std::move(data))
            {
            }

            [[nodiscard]] auto data() & noexcept -> T& { return m_data; }
            [[nodiscard]] auto data() const& noexcept -> T const& { return m_data; }

            [[nodiscard]] auto data() && noexcept -> T&& { return std::move(m_data); }
            [[nodiscard]] auto data() const&& noexcept -> T const&& { return std::move(m_data); }

            [[nodiscard]] auto has_left() const noexcept -> bool { return m_left.has_value(); }

            [[nodiscard]] auto has_right() const noexcept -> bool { return m_right.has_value(); }

            [[nodiscard]] auto left() & noexcept -> optional<node&> { return m_left.as_deref(); }
            [[nodiscard]] auto left() const& noexcept -> optional<node const&>
            { return m_left.as_deref(); }

            auto left() &&      = delete;
            auto left() const&& = delete;

            [[nodiscard]] auto right() & noexcept -> optional<node&> { return m_right.as_deref(); }
            [[nodiscard]] auto right() const& noexcept -> optional<node const&>
            { return m_right.as_deref(); }

            auto right() &&      = delete;
            auto right() const&& = delete;

            auto make_left(T data) noexcept -> T& { return m_left.emplace(std::move(data)).data(); }

            auto make_right(T data) noexcept -> T&
            { return m_right.emplace(std::move(data)).data(); }

            auto make_left(unique_handle<T> data_han) noexcept -> T&
            { return m_left.emplace(std::move(data_han)); }

            auto make_right(unique_handle<T> data_han) noexcept -> T&
            { return m_right.emplace(std::move(data_han)); }

            auto eject_left() noexcept -> optional<unique_handle<node>> { return m_left.eject(); }

            auto eject_right() noexcept -> optional<unique_handle<node>> { return m_right.eject(); }

        private:
            T m_data;
            optional<unique_handle<node>> m_left;
            optional<unique_handle<node>> m_right;
        };

        using T = int;
        class bst
        {
        public:
            using node_type = node<T>;

            auto insert(T data) noexcept -> optional<T&>
            {
                if (m_root.is_empty()) { return optional<T&>{ m_root.emplace(data).data() }; }
                return insert_at(**m_root, data);
            }

        private:
            auto insert_at(node_type& root, T data) noexcept -> optional<T&>
            {
                if (data < root.data()) {
                    if (!root.has_left()) { return optional<T&>{ root.make_left(data) }; }
                    return insert_at(root.left().value(), data);
                }
                if (data > root.data()) {
                    if (!root.has_right()) { return optional<T&>{ root.make_right(data) }; }
                    return insert_at(root.right().value(), data);
                }
                return {};
            }

        public:
            void remove(T data) noexcept
            {
                if (m_root.is_empty()) { return; }
                remove_from(m_root.as_deref(), data);
            }

        private:
            void remove_from(optional<node_type&> root, T data) noexcept
            {
                if (data < root->data()) {
                    remove_from(root->left(), data);
                } else if (data > root->data()) {
                    remove_from(root->right(), data);
                } else {
                    auto left  = root->eject_left();
                    auto right = root->eject_right();
                    if (left.is_empty() && right.is_empty()) {}
                }
            }

        public:
            auto dfs(const T& data) const noexcept -> bool { return dfs(m_root.as_deref(), data); }

        private:
            auto dfs(optional<const node_type&> root, const T& data) const noexcept -> bool
            {
                if (root.is_empty()) { return false; }
                if (data == root->data()) { return true; }
                bool left_res  = dfs(root->left(), data);
                bool right_res = dfs(root->right(), data);
                return left_res || right_res;
            }

            optional<unique_handle<node_type>> m_root;
        };

    } // namespace tree

    class coordinate
    {
    public:
        template <typename... Args>
        explicit coordinate(Args&&... args)
            : m_data_ptr(new T(std::forward<Args>(args)...))
        {
        }

        template <typename... Args>
        static auto create(Args&&... args) noexcept -> coordinate
        {
            return coordinate{ std::forward<Args>(args)... }; //
        }

        coordinate(const coordinate&) = delete;

        coordinate(coordinate&& src) noexcept
            : m_data_ptr(std::exchange(src.m_data_ptr, nullptr))
        {
            std::println("coordinate move con"); //
        }

        auto operator=(const coordinate&) -> coordinate& = delete;

        auto operator=(coordinate&& src) noexcept -> coordinate&
        {
            if (this != std::addressof(src)) { std::swap(m_data_ptr, src.m_data_ptr); }
            return *this;
        }

        ~coordinate() { delete m_data_ptr; }

    private:
        struct T
        {
            int m_x;
            int m_y;
        };
        T* m_data_ptr;
    };

    void func() noexcept
    {
        auto node = bst::storage<coordinate>::create(5, 6);
        std::println("Exiting func");
    }
} // namespace

int main()
{
    func();
    return 0;
}

/*
bst::storage create

optional<unique_handle<T>> create

bst::node create

coordinate create

coordin…
*/