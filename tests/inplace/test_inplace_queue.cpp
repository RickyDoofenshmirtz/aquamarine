#include "inplace_memory/inplace_queue.hpp"

#include <cstdlib>
#include <print>
#include <ranges>

namespace {
#define EXPECT(cond)                                                                               \
    do {                                                                                           \
        if (!(cond)) { return false; }                                                             \
    } while (false)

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
    }
}

int main()
{
    func();
    return EXIT_SUCCESS;
}