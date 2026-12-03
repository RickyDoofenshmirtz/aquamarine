#include "inplace_memory/inplace_queue.hpp"

#include <cstdlib>
#include <print>
#include <ranges>
#include <utility>

namespace {
#define EXPECT(cond)                                                                               \
    do {                                                                                           \
        if (!(cond)) { return false; }                                                             \
    } while (false)

    struct coordinate
    {
        coordinate(int x, int y)
            : m_x_ptr(new int(x)), m_y_ptr(new int(y))
        {
        }

        coordinate(const coordinate&) = delete;

        coordinate(coordinate&& src) noexcept
            : m_x_ptr(std::exchange(src.m_x_ptr, nullptr)),
              m_y_ptr(std::exchange(src.m_y_ptr, nullptr))
        {
        }

        auto operator=(const coordinate&) -> coordinate& = delete;

        auto operator=(coordinate&& src) noexcept -> coordinate&
        {
            if (&src == this) { return *this; }
            delete m_x_ptr;
            delete m_y_ptr;
            m_x_ptr = std::exchange(src.m_x_ptr, nullptr);
            m_y_ptr = std::exchange(src.m_y_ptr, nullptr);
            return *this;
        }

        ~coordinate()
        {
            delete m_x_ptr;
            delete m_y_ptr;
        }

        auto get_x() noexcept -> int& { return *m_x_ptr; }
        auto get_x() const noexcept -> int const& { return *m_x_ptr; }

        auto get_y() noexcept -> int& { return *m_y_ptr; }
        auto get_y() const noexcept -> int const& { return *m_y_ptr; }

        auto get() const noexcept -> std::pair<int, int> { return { get_x(), get_y() }; }

    private:
        int* m_x_ptr;
        int* m_y_ptr;
    };

    auto get_queue() noexcept
    {
        auto q = inplace_queue<int, 5>::create();
        q.push_back(48);
        q.push_back(73);
        q.push_back(16);
        return q;
    }

    void func() noexcept
    {
        inplace_queue q = get_queue();

        while (auto f = q.pop_back()) { std::print("{} ", *f); }
        std::println();

        q.push_back(46);
        q.push_back(78);
        q.push_back(53);
        q.push_back(14);
        q.push_back(35);
        q.push_back(97);

        while (auto f = q.pop_back()) { std::print("{} ", *f); }
        std::println();

        q.push_back(73);
        q.push_back(58);
        q.push_back(43);
        std::println("f = {}", q.front());
        std::println("b = {}", q.back());
        q.push_back(34);
        q.push_back(12);
        q.push_back(27);

        for (auto i : std::ranges::views::indices(q.size())) { std::print("{} ", q[i]); }
        std::println();

        while (auto f = q.pop_back()) { std::print("{} ", *f); }
        std::println();

        auto q1 = inplace_queue<coordinate, 10>::create();
        q1.unchecked_emplace_front(1, 2);
        q1.unchecked_emplace_back(5, 9);
        q1.unchecked_emplace_front(7, 3);
        for (auto i : std::ranges::views::indices(q1.size())) {
            auto [x, y] = q1[i].get();
            std::println("[{}, {}]", x, y);
        }
        auto q2 = std::move(q1);
        std::println("q1 size = {}", q1.size());
        std::println("q2 size = {}", q2.size());
        while (auto elm = q2.pop_back()) {
            auto [x, y] = elm->get();
            std::println("[{}, {}]", x, y);
        }
    }
} // namespace

int main()
{
    func();
    return EXIT_SUCCESS;
}