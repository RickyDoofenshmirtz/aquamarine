#include "inplace_memory/details.hpp"

#include <cstdlib>
#include <print>
#include <ranges>

namespace {
#define EXPECT(cond)                                                                               \
    do {                                                                                           \
        if (!(cond)) { return false; }                                                             \
    } while (false)

    auto func() noexcept -> bool
    {
        auto i = details::circular_index<5>::zero();
        for (auto _ : std::ranges::views::indices(20)) {
            std::print("{} ", i.unwrap());
            i = i.next();
        }
        std::println();
        i = 0;

        for (auto _ : std::ranges::views::indices(20)) {
            std::print("{} ", i.unwrap());
            i = i.prev();
        }
        std::println();

        i = 0;
        i = i - 0;
        std::println("{}", i.unwrap());

        return true;
    }
}

int main()
{
    if (!func()) { return EXIT_FAILURE; }

    static constexpr auto x = details::circular_index<5>::zero();

    static_assert((x - 0).unwrap() == 0);
    static_assert((x - 1).unwrap() == 4);
    static_assert((x - 2).unwrap() == 3);
    static_assert((x - 3).unwrap() == 2);
    static_assert((x - 4).unwrap() == 1);
    static_assert((x - 5).unwrap() == 0);
    static_assert((x - 6).unwrap() == 4);
    static_assert((x - 7).unwrap() == 3);
    static_assert((x - 8).unwrap() == 2);
    static_assert((x - 9).unwrap() == 1);
    static_assert((x - 10).unwrap() == 0);

    static_assert((x + 0).unwrap() == 0);
    static_assert((x + 1).unwrap() == 1);
    static_assert((x + 2).unwrap() == 2);
    static_assert((x + 3).unwrap() == 3);
    static_assert((x + 4).unwrap() == 4);
    static_assert((x + 5).unwrap() == 0);
    static_assert((x + 6).unwrap() == 1);
    static_assert((x + 7).unwrap() == 2);
    static_assert((x + 8).unwrap() == 3);
    static_assert((x + 9).unwrap() == 4);
    static_assert((x + 10).unwrap() == 0);

    return EXIT_SUCCESS;
}