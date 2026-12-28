#include "memory/unique_handle.hpp"
#include "utils/optional.hpp"

#include <cstddef>
#include <cstdlib>
#include <type_traits>
#include <utility>

#define EXPECT(cond)                                                                               \
    do {                                                                                           \
        if (!(cond)) { return false; }                                                             \
    } while (false)

namespace {

    struct counter
    {
        static void reset() noexcept { m_cnt = 0; }
        static auto count() noexcept -> std::size_t { return m_cnt; }

        static void increment() noexcept { ++m_cnt; }
        static void decrement() noexcept { --m_cnt; }

    private:
        static std::size_t m_cnt;
    };

    std::size_t counter::m_cnt{};

    template <typename T>
    class node
    {
    public:
        template <typename... Args>
            requires(std::is_constructible_v<T, Args...>)
        explicit node(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
            : m_data(std::forward<Args>(args)...)
        {
        }

        auto data() & noexcept -> T& { return m_data; }
        auto data() const& noexcept -> T const& { return m_data; }
        auto data() && noexcept -> T { return std::move(m_data); }
        auto data() const&& = delete;

        auto has_next() const noexcept -> bool { return m_next.has_value(); }

        auto next_ref() noexcept -> optional<node&> { return m_next.as_deref(); }
        auto next_ref() const noexcept -> optional<node const&> { return m_next.as_deref(); }

        template <typename... Args>
            requires(std::is_constructible_v<T, Args...>)
        auto emplace_next(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
            -> node&
        {
            return m_next.emplace_or_throw(std::forward<Args>(args)...); //
        }

    private:
        T m_data;
        optional<unique_handle<node>> m_next;
    };

    template <typename T>
    class singly_linked_list
    {
    public:
        using value_type = T;
        using node_ref   = optional<node<T>&>;
        using cnode_ref  = optional<node<T> const&>;

        auto size() const noexcept -> std::size_t
        {
            if (!m_head) { return 0; }
            std::size_t len{ 1 };
            cnode_ref curr = m_head.as_deref();
            while (curr->has_next()) {
                ++len;
                curr = curr->next_ref();
            }
            return len;
        }

        template <typename... Args>
        auto emplace(Args&&... args) -> T&
        {
            if (m_head.is_empty()) { return m_head.emplace(std::forward<Args>(args)...).data(); }
            node_ref curr = m_head.as_deref();
            while (curr->has_next()) { curr = curr->next_ref(); }
            return curr->emplace_next(std::forward<Args>(args)...).data();
        }

    private:
        optional<unique_handle<node<T>>> m_head;
    };

    auto test_emplace() noexcept -> bool
    {
        auto list = singly_linked_list<int>{};
        EXPECT(list.size() == 0);
        {
            auto& x = list.emplace(5);
            EXPECT(x == 5);
            EXPECT(list.size() == 1);
        }
        {
            auto& x = list.emplace(6);
            EXPECT(x == 6);
            EXPECT(list.size() == 2);
        }
        return true;
    }

    auto test_dest_calls() noexcept -> bool
    {
        {
            counter::reset();
            struct entity
            {
                entity()                                     = default;
                entity(entity const&)                        = delete;
                auto operator=(entity const&)                = delete;
                entity(entity&&) noexcept                    = default;
                auto operator=(entity&&) noexcept -> entity& = default;
                ~entity() { counter::increment(); }
            };
            auto list = singly_linked_list<entity>{};
            list.emplace();
            list.emplace();
            list.emplace();
            list.emplace();
            list.emplace();
        }
        EXPECT(counter::count() == 5);
        return true;
    }

    auto test_moves() noexcept -> bool
    {
        auto list1 = singly_linked_list<int>{};
        list1.emplace(5);
        list1.emplace(7);
        list1.emplace(6);
        list1.emplace(2);
        list1.emplace(4);
        EXPECT(list1.size() == 5);
        auto list2 = std::move(list1);
        EXPECT(list1.size() == 0);
        EXPECT(list2.size() == 5);
        return true;
    }

    auto test_constness() noexcept -> bool
    {
        auto elm        = unique_handle<node<int>>::create(100);
        const auto celm = unique_handle<node<int>>::create(101);
        EXPECT(elm->data() == 100);
        EXPECT(celm->data() == 101);
        static_assert(std::is_same_v<decltype(*elm), node<int>&>);
        static_assert(std::is_same_v<decltype(*celm), node<int> const&>);
        static_assert(std::is_same_v<decltype(elm.value()), node<int>&>);
        static_assert(std::is_same_v<decltype(celm.value()), node<int> const&>);
        static_assert(std::is_same_v<decltype(elm->data()), int&>);
        static_assert(std::is_same_v<decltype(celm->data()), int const&>);
        return true;
    }

    auto perform_test() noexcept -> bool
    {
        EXPECT(test_emplace());
        EXPECT(test_dest_calls());
        EXPECT(test_moves());
        EXPECT(test_constness());
        return true;
    }
} // namespace

int main()
{
    if (!perform_test()) { return EXIT_FAILURE; }
    return EXIT_SUCCESS;
}