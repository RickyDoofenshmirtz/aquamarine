#include "memory/unique_handle.hpp"
#include "utils/optional.hpp"

#include <cstdlib>
#include <type_traits>
#include <utility>

#define EXPECT(cond)                                                                               \
    do {                                                                                           \
        if (!(cond)) { return false; }                                                             \
    } while (false)

namespace {
    struct coordinate
    {
        int x{};
        int y{};

        auto unwrap() const noexcept -> std::pair<int, int> { return { x, y }; }
    };

    struct entity
    {
        int x = 0;

        auto unwrap() noexcept -> int& { return x; }
        auto unwrap() const noexcept -> int const& { return x; }
    };

    /**
     * @brief A value symantic type holding a value
     *
     */
    template <typename T>
    struct A_val
    {
        T data;

        template <typename... Args>
        explicit A_val(Args&&... args) noexcept
            : data(std::forward<Args>(args)...)
        {
        }

        auto operator*() noexcept -> T& { return data; }
        auto operator*() const noexcept -> T const& { return data; }

        auto operator->() noexcept
        {
            if constexpr (requires { data.operator->(); }) {
                return data.operator->();
            } else {
                return std::addressof(data);
            }
        }

        auto operator->() const noexcept
        {
            if constexpr (requires { data.operator->(); }) {
                return data.operator->();
            } else {
                return std::addressof(data);
            }
        }

        /**
         * @brief decltype(auto) return type deduction is needed because data.unwrap() may return an
         * l-value or r-value
         *
         * @return decltype(auto)
         */
        auto unwrap() & noexcept -> decltype(auto)
        {
            if constexpr (requires { data.unwrap(); }) {
                return data.unwrap();
            } else {
                return (data); // NOLINT
            }
        }

        auto unwrap() const& noexcept -> decltype(auto)
        {
            if constexpr (requires { data.unwrap(); }) {
                return data.unwrap();
            } else {
                return (data); // NOLINT
            }
        }

        auto unwrap() &&      = delete;
        auto unwrap() const&& = delete;
    };

    /**
     * @brief A value symantic type holding a value
     *
     */
    template <typename T>
    struct B_val
    {
        T data;

        template <typename... Args>
        explicit B_val(Args&&... args) noexcept
            : data(std::forward<Args>(args)...)
        {
        }

        auto operator*() noexcept -> T& { return data; }
        auto operator*() const noexcept -> T const& { return data; }

        auto operator->() noexcept
        {
            if constexpr (requires { data.operator->(); }) {
                return data.operator->();
            } else {
                return std::addressof(data);
            }
        }

        auto operator->() const noexcept
        {
            if constexpr (requires { data.operator->(); }) {
                return data.operator->();
            } else {
                return std::addressof(data);
            }
        }

        /**
         * @brief decltype(auto) return type deduction is needed because data.unwrap() may return an
         * l-value or r-value
         *
         * @return decltype(auto)
         */
        auto unwrap() & noexcept -> decltype(auto)
        {
            if constexpr (requires { data.unwrap(); }) {
                return data.unwrap();
            } else {
                return (data); // NOLINT
            }
        }

        auto unwrap() const& noexcept -> decltype(auto)
        {
            if constexpr (requires { data.unwrap(); }) {
                return data.unwrap();
            } else {
                return (data); // NOLINT
            }
        }

        auto unwrap() &&      = delete;
        auto unwrap() const&& = delete;
    };

    /**
     * @brief A value symantic type holding a pointer
     *
     */
    template <typename T>
    struct A_ptr
    {
        T* data_ptr;

        template <typename... Args>
        explicit A_ptr(Args&&... args)
            : data_ptr(new T(std::forward<Args>(args)...))
        {
        }

        A_ptr(const A_ptr&)          = delete;
        auto operator=(const A_ptr&) = delete;

        A_ptr(A_ptr&& src) noexcept
            : data_ptr(std::exchange(src.data_ptr, nullptr))
        {
        }

        auto operator=(A_ptr&& src) noexcept -> A_ptr&
        {
            if (this == &src) [[unlikely]] { return *this; }
            delete data_ptr;
            data_ptr = std::exchange(src.data_ptr, nullptr);
            return *this;
        }

        ~A_ptr() noexcept { delete data_ptr; }

        auto operator*() noexcept -> T& { return *data_ptr; }
        auto operator*() const noexcept -> T const& { return *data_ptr; }

        auto operator->() noexcept
        {
            if constexpr (requires { data_ptr->operator->(); }) {
                return data_ptr->operator->();
            } else {
                return data_ptr;
            }
        }

        /**
         * @brief this needs to treat `data` as const because pointer semantics has shallow
         * constness.
         * inside else branch an explicit static cast to const pointer is required.
         *
         */
        auto operator->() const noexcept
        {
            if constexpr (requires { std::as_const(*data_ptr).operator->(); }) {
                return std::as_const(*data_ptr).operator->();
            } else {
                return static_cast<T const*>(data_ptr);
            }
        }

        auto unwrap() & noexcept -> decltype(auto)
        {
            if constexpr (requires { data_ptr->unwrap(); }) {
                return data_ptr->unwrap();
            } else {
                return *data_ptr; // parantheses are not needed to deduce a referernce type if
                                  // dereference a pointer
            }
        }

        auto unwrap() const& noexcept -> decltype(auto)
        {
            if constexpr (requires { std::as_const(*data_ptr).unwrap(); }) {
                return std::as_const(*data_ptr).unwrap();
            } else {
                return static_cast<T const&>(*data_ptr);
            }
        }

        auto unwrap() &&      = delete;
        auto unwrap() const&& = delete;
    };

    template <typename T>
    A_ptr(T) -> A_ptr<T>;

    auto test(auto& elm) noexcept -> bool
    {
        elm->x = 6;
        EXPECT(elm.unwrap() == 6);

        auto elm_ref = elm.as_ref();
        elm_ref->x   = 7;
        EXPECT(elm.unwrap() == 7);
        EXPECT(elm_ref.unwrap() == 7);

        return true;
    }

    auto func() noexcept -> bool
    {
        {
            const auto elm = unique_handle<int>::create(5);
            auto& x        = elm.unwrap();
            static_assert(std::is_same_v<decltype(elm.unwrap()), int const&>);
            static_assert(std::is_same_v<decltype(x), int const&>);
        }
        {
            const auto elm =
                A_ptr<A_val<unique_handle<entity>>>{ unique_handle<entity>::create(5) };
            auto& x = elm->x;
            static_assert(std::is_same_v<decltype(elm.unwrap()), int const&>);
            static_assert(std::is_same_v<decltype(x), int const&>);
        }
        {
            const auto elm = unique_handle<A_val<A_ptr<entity>>>::create(5);
            auto& x        = elm->x;
            static_assert(std::is_same_v<decltype(elm.unwrap()), int const&>);
            static_assert(std::is_same_v<decltype(x), int const&>);
        }
        {
            const auto elm = optional<A_val<A_ptr<entity>>>::create(5);
            auto& x        = elm->x;
            static_assert(std::is_same_v<decltype(elm.unwrap()), int const&>);
            static_assert(std::is_same_v<decltype(x), int const&>);
        }
        {
            const auto elm = optional<unique_handle<A_val<A_ptr<entity>>>>::create(5);
            auto& x        = elm->x;
            static_assert(std::is_same_v<decltype(elm.unwrap()), int const&>);
            static_assert(std::is_same_v<decltype(x), int const&>);
        }
        {
            const auto elm = optional<unique_handle<A_val<A_ptr<entity>>>>::create(5);
            auto elm_ref   = elm.as_ref();
            auto& x        = elm_ref->x;
            static_assert(std::is_same_v<decltype(elm_ref.unwrap()), int const&>);
            static_assert(std::is_same_v<decltype(x), int const&>);
        }
        {
            auto elm = optional<A_val<A_ptr<B_val<entity>>>>::create(5);
            auto ref = elm.as_deref();
            static_assert(std::is_same_v<decltype(ref), optional<int&>>);
        }
        {
            const auto elm = optional<A_val<A_ptr<B_val<entity>>>>::create(5);
            auto ref       = elm.as_deref();
            static_assert(std::is_same_v<decltype(ref), optional<int const&>>);
        }
        {
            auto elm         = optional<A_val<A_ptr<B_val<entity>>>>::create(5);
            auto deref       = elm.as_deref();
            auto const_deref = elm.as_const_deref();
            static_assert(std::is_same_v<decltype(deref), optional<int&>>);
            static_assert(std::is_same_v<decltype(const_deref), optional<int const&>>);
        }
        {
            const auto elm   = optional<A_val<A_ptr<B_val<entity>>>>::create(5);
            auto deref       = elm.as_deref();
            auto const_deref = elm.as_const_deref();
            static_assert(std::is_same_v<decltype(deref), optional<int const&>>);
            static_assert(std::is_same_v<decltype(const_deref), optional<int const&>>);
        }
        {
            auto elm         = optional<unique_handle<A_val<A_ptr<entity>>>>::create(5);
            auto ref         = elm.as_deref();
            auto const_deref = elm.as_const_deref();
            static_assert(std::is_same_v<decltype(ref), optional<int&>>);
            static_assert(std::is_same_v<decltype(const_deref), optional<int const&>>);
        }
        {
            auto elm = optional<A_val<A_ptr<B_val<coordinate>>>>::create(5, 6);
            // auto ref = elm.as_deref(); // should be compile time error
        }
        {
            auto elm = unique_handle<A_val<B_val<coordinate>>>::create(5, 6);
            EXPECT(elm.unwrap().first == 5);
            EXPECT(elm.unwrap().second == 6);

            elm->x      = 7;
            elm->y      = 8;
            auto [x, y] = elm.unwrap();
            EXPECT(x == 7);
            EXPECT(y == 8);
        }
        {
            auto elm = optional<A_val<B_val<entity>>>::create(5);
            EXPECT(test(elm));
            const auto elm2 = elm;
            static_assert(std::is_same_v<decltype(elm2.unwrap()), int const&>);
        }
        {
            auto elm = optional<unique_handle<A_val<B_val<entity>>>>::create(5);
            EXPECT(test(elm));
        }

        return true;
    }

} // namespace

int main()
{
    if (!func()) { return EXIT_FAILURE; }
    return EXIT_SUCCESS;
}