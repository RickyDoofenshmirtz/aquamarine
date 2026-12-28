#include "memory/unique_handle.hpp"

#include <cstdlib>
#include <type_traits>
#include <utility>

#define EXPECT(cond)                                                                               \
    do {                                                                                           \
        if (!(cond)) { return false; }                                                             \
    } while (false)

namespace {
    template <typename T>
    using box = unique_handle<T>;

    struct coordinate { int x, y; };

    using point = unique_handle<coordinate>;

    template <typename T>
    class entity
    {
    public:
        template <typename... Args>
        static auto create(Args&&... args) noexcept -> entity
        {
            return entity{ std::forward<Args>(args)... }; //
        }

    private:
        template <typename... Args>
        explicit entity(Args&&... args) noexcept
            : m_data(std::forward<Args>(args)...)
        {
        }

        T m_data;
    };

    auto test_construction() noexcept -> bool
    {
        {
            auto elm = point::create(5, 6);
            static_assert(std::is_same_v<decltype(elm), point>);
            EXPECT(!elm.null_after_move());
            auto opt_elm = point::try_create(5, 6);
            static_assert(std::is_same_v<decltype(opt_elm), optional<point>>);
        }
        {
            using ent = entity<coordinate>;
            auto elm  = unique_handle<ent>::create(5, 6);
            static_assert(std::is_same_v<decltype(elm), unique_handle<ent>>);
            static_assert(std::is_same_v<decltype(*elm), ent&>);
        }
        return true;
    }

    auto test_constness() noexcept -> bool
    {
        {
            using T        = entity<coordinate>;
            using ent      = unique_handle<T>;
            const auto elm = ent::create(5, 6);
            static_assert(std::is_same_v<decltype(elm), const ent>);
            static_assert(std::is_same_v<decltype(*elm), T const&>);
        }
        return true;
    }

    auto test_optional_handle() noexcept -> bool
    {
        static_assert(
            sizeof(unique_handle<coordinate>) == sizeof(optional<unique_handle<coordinate>>));
        return true;
    }

    auto perform_test() noexcept -> bool
    {
        EXPECT(test_construction());
        EXPECT(test_constness());
        EXPECT(test_optional_handle());
        return true;
    }
} // namespace

int main()
{
    if (!perform_test()) { return EXIT_FAILURE; }
    return EXIT_SUCCESS;
}