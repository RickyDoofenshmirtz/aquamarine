#include "memory/non_null.hpp"
#include "utils/optional.hpp"
#include "utils/traits.hpp"

#include <cstdlib>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#define EXPECT(cond)                                                                               \
    do {                                                                                           \
        if (!(cond)) { return false; }                                                             \
    } while (false)

#define DEFINE_CLASS(name)                                                                         \
    template <typename T>                                                                          \
    struct name                                                                                    \
    {                                                                                              \
        T data;                                                                                    \
                                                                                                   \
        template <typename... Args>                                                                \
        explicit name(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)        \
            : data(std::forward<Args>(args)...)                                                    \
        {                                                                                          \
        }                                                                                          \
                                                                                                   \
        auto operator*(this auto&& self) noexcept -> decltype(auto)                                \
        { return std::forward_like<decltype(self)>(self.data); }                                   \
                                                                                                   \
        auto operator->(this auto self) noexcept                                                   \
        {                                                                                          \
            if constexpr (requires {                                                               \
                              std::forward_like<decltype(self)>(self.data.operator->());           \
                          }) {                                                                     \
                return std::forward_like<decltype(self)>(self.data.operator->());                  \
            } else {                                                                               \
                return std::forward_like<decltype(self)>(std::addressof(self.data));               \
            }                                                                                      \
        }                                                                                          \
                                                                                                   \
        auto deref(this auto&& self) noexcept -> decltype(auto)                                    \
        {                                                                                          \
            if constexpr (is_dereferenceable<T>) {                                                 \
                return std::forward_like<decltype(self)>(self.data.deref());                       \
            } else {                                                                               \
                return std::forward_like<decltype(self)>(self.data);                               \
            }                                                                                      \
        }                                                                                          \
    };                                                                                             \
                                                                                                   \
    template <typename T>                                                                          \
    name(T)->name<T>

namespace {
    struct coordinate
    {
        int x;
        int y;
    };

    DEFINE_CLASS(A);
    DEFINE_CLASS(B);
    DEFINE_CLASS(C);
    DEFINE_CLASS(D);

    auto test_1() noexcept -> bool
    {
        try {
            auto _ = non_null<coordinate>::create_or_throw(nullptr);
            return false;
        } catch (const invalid_non_null& err) {
            return true;
        } catch (...) {
            return false;
        }
    }

    auto test_2() noexcept -> bool
    {
        auto test = [](optional<non_null<coordinate>>& opt_elm) -> bool
        {
            EXPECT(opt_elm.has_value());
            auto& elm    = *opt_elm;
            auto& [x, y] = *elm;
            EXPECT(x == 5);
            EXPECT(y == 6);
            return true;
        };
        {
            auto opt_elm = non_null<coordinate>::try_create(new(std::nothrow) coordinate(5, 6));
            EXPECT(test(opt_elm));
            delete opt_elm.ptr();
        }
        {
            auto opt_elm =
                optional<non_null<coordinate>>::create(new(std::nothrow) coordinate(5, 6));
            EXPECT(test(opt_elm));
            delete opt_elm.ptr();
        }
        return true;
    }

    auto test_deref() noexcept -> bool
    {
        {
            auto ptr = new(std::nothrow) coordinate(5, 6);
            auto elm = A{ B{ C{ D{ non_null<coordinate>{ ptr } } } } };
            EXPECT(elm->x == 5);
            EXPECT(elm->y == 6);
            auto [x, y] = elm.deref();
            EXPECT(x == 5);
            EXPECT(y == 6);
            delete ptr;
        }
        {
            auto _   = non_null<A<B<C<D<coordinate>>>>>::create(new(std::nothrow)
                                                                    A<B<C<D<coordinate>>>>(5, 6));
            auto elm = non_null{ new(std::nothrow) A<B<C<D<coordinate>>>>(5, 6) };
            EXPECT(elm->x == 5);
            EXPECT(elm->y == 6);
            auto [x, y] = elm.deref();
            EXPECT(x == 5);
            EXPECT(y == 6);
            delete elm.ptr();
        }
        return true;
    }

    auto test_constness() noexcept -> bool
    {
        {
            auto ptr             = new(std::nothrow) coordinate(5, 6);
            auto elm             = A{ B{ C{ D{ non_null<coordinate>{ ptr } } } } };
            const auto const_elm = A{ B{ C{ D{ non_null<coordinate>{ ptr } } } } };
            static_assert(std::is_same_v<decltype(elm.deref()), coordinate&>);
            static_assert(std::is_same_v<decltype(const_elm.deref()), const coordinate&>);
            delete ptr;
        }
        {
            auto elm             = non_null{ new(std::nothrow) A<B<C<D<coordinate>>>>(5, 6) };
            const auto const_elm = non_null{ new(std::nothrow) A<B<C<D<coordinate>>>>(5, 6) };
            static_assert(std::is_same_v<decltype(elm.deref()), coordinate&>);
            static_assert(std::is_same_v<decltype(const_elm.deref()), const coordinate&>);
            delete elm.ptr();
        }
        return true;
    }

    auto test_optional_non_null() noexcept -> bool
    {
        static_assert(sizeof(optional<non_null<coordinate>>) == sizeof(coordinate*));
        {
            auto opt_elm = optional<non_null<coordinate>>{};
            EXPECT(opt_elm.is_empty());
        }
        {
            auto ptr     = new(std::nothrow) coordinate(5, 6);
            auto opt_elm = optional{ ptr };
            static_assert(std::is_same_v<decltype(opt_elm), optional<non_null<coordinate>>>);
            delete ptr;
        }
        {
            auto ptr                 = new(std::nothrow) coordinate(5, 6);
            auto opt_elm             = A{ B{ C{ D{ optional{ non_null<coordinate>{ ptr } } } } } };
            const auto const_opt_elm = A{ B{ C{ D{ optional{ non_null<coordinate>{ ptr } } } } } };
            static_assert(std::is_same_v<decltype(opt_elm.deref()), coordinate&>);
            static_assert(std::is_same_v<decltype(const_opt_elm.deref()), const coordinate&>);
            delete ptr;
        }
        {
            auto opt_elm = optional{ non_null{ new(std::nothrow) A<B<C<D<coordinate>>>>(5, 6) } };
            const auto const_opt_elm =
                optional{ non_null{ new(std::nothrow) A<B<C<D<coordinate>>>>(5, 6) } };
            static_assert(std::is_same_v<decltype(opt_elm.deref()), coordinate&>);
            static_assert(std::is_same_v<decltype(const_opt_elm.deref()), const coordinate&>);
            static_assert(std::is_same_v<decltype(opt_elm.as_deref()), optional<coordinate&>>);
            static_assert(
                std::is_same_v<decltype(const_opt_elm.as_deref()), optional<coordinate const&>>);
            delete opt_elm.ptr();
        }
        return true;
    }

    auto test_with_const_pointer() noexcept -> bool
    {
        {
            int* const ptr = new(std::nothrow) int(5);
            auto elm       = non_null{ ptr };
            auto& x        = *elm;
            static_assert(std::is_same_v<decltype(x), int&>);
            delete ptr;
        }
        {
            int const* ptr = new(std::nothrow) int(5);
            auto elm       = non_null{ ptr };
            auto& x        = *elm;
            static_assert(std::is_same_v<decltype(x), int const&>);
            delete ptr;
        }
        {
            coordinate const* ptr = new(std::nothrow) coordinate(5, 6);
            auto opt_elm          = optional{ ptr };
            static_assert(std::is_same_v<decltype(opt_elm.deref()), coordinate const&>);
            static_assert(
                std::is_same_v<decltype(opt_elm.as_ref()), optional<non_null<coordinate const>&>>);
            static_assert(
                std::is_same_v<decltype(opt_elm.as_deref()), optional<coordinate const&>>);
            delete ptr;
        }
        {
            coordinate* ptr    = new(std::nothrow) coordinate(5, 6);
            const auto opt_elm = optional{ ptr };
            static_assert(std::is_same_v<decltype(opt_elm.deref()), coordinate const&>);
            static_assert(
                std::is_same_v<decltype(opt_elm.as_ref()), optional<non_null<coordinate> const&>>);
            static_assert(
                std::is_same_v<decltype(opt_elm.as_deref()), optional<coordinate const&>>);
            delete ptr;
        }
        {
            coordinate const* ptr = new(std::nothrow) coordinate(5, 6);
            const auto opt_elm    = optional{ ptr };
            static_assert(std::is_same_v<decltype(opt_elm.deref()), coordinate const&>);
            static_assert(std::is_same_v<
                          decltype(opt_elm.as_ref()),
                          optional<non_null<coordinate const> const&>>);
            static_assert(
                std::is_same_v<decltype(opt_elm.as_deref()), optional<coordinate const&>>);
            delete ptr;
        }
        return true;
    }

    auto perform_test() -> bool
    {
        EXPECT(test_1());
        EXPECT(test_2());
        EXPECT(test_deref());
        EXPECT(test_constness());
        EXPECT(test_optional_non_null());
        EXPECT(test_with_const_pointer());
        return true;
    }
} // namespace

int main()
{
    if (!perform_test()) { return EXIT_FAILURE; }
    return EXIT_SUCCESS;
}