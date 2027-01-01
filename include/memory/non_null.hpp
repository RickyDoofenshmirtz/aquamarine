#ifndef NON_NULL_HPP
#define NON_NULL_HPP

#include "utils/optional.hpp"
#include "utils/traits.hpp"

#include <bit>
#include <cassert>
#include <exception>
#include <utility>

struct invalid_non_null : std::exception
{
    auto what() const noexcept -> char const* override { return "non_null cannot be null"; }
};

struct dangaling_non_null : std::exception
{
    auto what() const noexcept -> char const* override
    {
        return "dereferencing a dangling non_null"; //
    }
};

template <typename T>
class non_null
{
    friend class optional<non_null<T>>;

public:
    explicit non_null(T* ptr) noexcept
        : m_ptr(ptr)
    {
    }

    static auto create(T* ptr) noexcept -> non_null
    {
        assert(ptr != nullptr);
        return non_null{ ptr };
    }

    static auto try_create(T* ptr) noexcept -> optional<non_null>
    {
        return optional<non_null>::create(ptr); //
    }

    static auto create_or_throw(T* ptr) -> non_null
    {
        if (ptr == nullptr) { throw invalid_non_null{}; }
        return non_null{ ptr };
    }

    [[nodiscard]]
    static auto dangling_ptr() noexcept -> T*
    {
        return std::bit_cast<T*>(alignof(T)); //
    }

    [[nodiscard]] static auto dangling() noexcept -> non_null { return non_null{ dangling_ptr() }; }

    [[nodiscard]] auto ptr() noexcept -> T* { return m_ptr; }
    [[nodiscard]] auto ptr() const noexcept -> T const* { return m_ptr; }

    void throw_if_unsafe() const
    {
        if (m_ptr == nullptr) { throw invalid_non_null{}; }
        if (m_ptr == non_null::dangling().ptr()) { throw dangaling_non_null{}; }
    }

    [[nodiscard]] auto move_out() noexcept { return non_null{ std::exchange(m_ptr, nullptr) }; }

    [[nodiscard]] auto valueless_after_move() const noexcept -> bool { return m_ptr == nullptr; }

    [[nodiscard]]
    auto operator*() noexcept -> T&
    {
        assert(is_safe_to_deref());
        return *m_ptr;
    }

    [[nodiscard]]
    auto operator*() const noexcept -> T const&
    {
        assert(is_safe_to_deref());
        return *m_ptr;
    }

    auto value() -> T&
    {
        throw_if_unsafe();
        return *m_ptr;
    }

    auto value() const -> T const&
    {
        throw_if_unsafe();
        return *m_ptr;
    }

    [[nodiscard]]
    auto operator->()
    {
        assert(is_safe_to_deref());
        T& elm = *m_ptr;
        if constexpr (requires { elm.operator->(); }) {
            return elm.operator->();
        } else {
            return m_ptr;
        }
    }

    [[nodiscard]]
    auto operator->() const
    {
        assert(is_safe_to_deref());
        T const& elm = std::as_const(*m_ptr);
        if constexpr (requires { elm.operator->(); }) {
            return elm.operator->();
        } else {
            return static_cast<T const*>(m_ptr);
        }
    }

    [[nodiscard]]
    auto checked_unwrap() -> decltype(auto)
    {
        throw_if_unsafe();
        return unwrap();
    }

    [[nodiscard]]
    auto checked_unwrap() const -> decltype(auto)
    {
        throw_if_unsafe();
        return unwrap();
    }

    [[nodiscard]]
    auto unwrap() noexcept -> decltype(auto)
    {
        assert(is_safe_to_deref());
        T& elm = *m_ptr;
        if constexpr (requires { elm.unwrap(); }) {
            return elm.unwrap();
        } else {
            return elm;
        }
    }

    [[nodiscard]]
    auto unwrap() const noexcept -> decltype(auto)
    {
        assert(is_safe_to_deref());
        T const& elm = std::as_const(*m_ptr);
        if constexpr (requires { elm.unwrap(); }) {
            return elm.unwrap();
        } else {
            return elm;
        }
    }

    [[nodiscard]]
    auto checked_deref() -> decltype(auto)
    {
        throw_if_unsafe();
        return deref();
    }

    [[nodiscard]]
    auto checked_deref() const -> decltype(auto)
    {
        throw_if_unsafe();
        return deref();
    }

    [[nodiscard]]
    auto deref() noexcept -> decltype(auto)
    {
        assert(is_safe_to_deref());
        T& elm = *m_ptr;
        if constexpr (dereferenceable<T>) {
            return elm.deref();
        } else {
            return elm;
        }
    }

    [[nodiscard]]
    auto deref() const noexcept -> decltype(auto)
    {
        assert(is_safe_to_deref());
        T const& elm = std::as_const(*m_ptr);
        if constexpr (const_dereferenceable<T>) {
            return elm.deref();
        } else {
            return elm;
        }
    }

private:
    [[nodiscard]]
    auto is_safe_to_deref() const noexcept -> bool
    {
        return m_ptr != nullptr && m_ptr != non_null::dangling().ptr(); //
    }

    T* m_ptr;
};

template <typename T>
non_null(T*) -> non_null<T>;

template <typename T>
non_null(T const*) -> non_null<const T>;

template <typename T>
class optional<non_null<T>>
{
public:
    using value_type     = T;
    using iterator       = T*;
    using const_iterator = T const*;

    optional() noexcept
        : m_nn(nullptr)
    {
    }

    explicit optional(T* ptr) noexcept
        : m_nn(ptr)
    {
    }

    explicit optional(non_null<T> nn) noexcept
        : m_nn(nn)
    {
    }

    [[nodiscard]] static auto create(T* ptr) noexcept -> optional { return optional{ ptr }; }

    [[nodiscard]] explicit operator bool() const noexcept { return m_nn.m_ptr != nullptr; }

    [[nodiscard]] auto has_value() const noexcept -> bool { return m_nn.m_ptr != nullptr; }

    [[nodiscard]] auto is_empty() const noexcept -> bool { return m_nn.m_ptr == nullptr; }

    [[nodiscard]] auto ptr() noexcept -> T* { return m_nn.ptr(); }
    [[nodiscard]] auto ptr() const noexcept -> T const* { return m_nn.ptr(); }

    [[nodiscard]] auto begin() noexcept -> iterator { return has_value() ? m_nn.m_ptr : nullptr; }
    [[nodiscard]] auto begin() const noexcept -> const_iterator
    {
        return has_value() ? m_nn.m_ptr : nullptr; //
    }

    [[nodiscard]] auto end() noexcept -> iterator { return begin() + has_value(); }
    [[nodiscard]] auto end() const noexcept -> const_iterator { return begin() + has_value(); }

    [[nodiscard]] auto operator*() noexcept -> non_null<T>&
    {
        assert(has_value());
        return m_nn;
    }

    [[nodiscard]] auto operator*() const noexcept -> non_null<T> const&
    {
        assert(has_value());
        return m_nn;
    }

    [[nodiscard]] auto operator->(this auto&& self) { return self.m_nn.operator->(); }

    [[nodiscard]]
    auto value() -> non_null<T>&
    {
        m_nn.throw_if_unsafe();
        return m_nn;
    }

    [[nodiscard]]
    auto value() const -> non_null<T> const&
    {
        m_nn.throw_if_unsafe();
        return m_nn;
    }

    [[nodiscard]] auto unwrap(this auto&& self) -> decltype(auto) { return self.m_nn.unwrap(); }

    [[nodiscard]]
    auto deref(this auto&& self) noexcept -> decltype(auto)
    {
        return self.m_nn.deref(); //
    }

    [[nodiscard]]
    auto as_ref() noexcept -> optional<non_null<T>&>
    {
        if (is_empty()) { return {}; }
        return opt::as_ref(m_nn);
    }

    [[nodiscard]]
    auto as_ref() const noexcept -> optional<non_null<T> const&>
    {
        if (is_empty()) { return {}; }
        return opt::as_ref(m_nn);
    }

    [[nodiscard]]
    auto as_deref(this auto&& self) noexcept
    {
        if (self.is_empty()) { return optional<decltype(self.m_nn.deref())>{}; }
        return opt::as_ref(self.m_nn.deref());
    }

private:
    non_null<T> m_nn;
};

template <typename T>
optional(T*) -> optional<non_null<T>>;

template <typename T>
optional(T const*) -> optional<non_null<const T>>;

#endif
