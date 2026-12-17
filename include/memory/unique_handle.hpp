#pragma once

#include "utils/optional.hpp"
#include "utils/traits.hpp"

#include <algorithm>
#include <cassert>
#include <exception>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

template <typename T>
    requires(std::is_same_v<T, std::remove_cvref_t<T>>)
class unique_handle
{
    friend class optional<unique_handle<T>>;

public:
    using value_type = T;

    template <typename... Args>
        requires(std::is_nothrow_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create(Args&&... args) noexcept -> unique_handle
    {
        void* ptr = ::operator new(sizeof(T), std::nothrow);
        if (ptr == nullptr) [[unlikely]] { std::terminate(); }
        T* data_ptr = new(ptr) T(std::forward<Args>(args)...);
        return unique_handle{ data_ptr };
    }

    template <typename... Args>
        requires(is_only_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create(Args&&... args) noexcept -> unique_handle
    {
        void* ptr = ::operator new(sizeof(T), std::nothrow);
        if (ptr == nullptr) [[unlikely]] { std::terminate(); }
        T* data_ptr = new(ptr) T(T::create(std::forward<Args>(args)...));
        return unique_handle{ data_ptr };
    }

    [[nodiscard]]
    static auto default_create() noexcept -> unique_handle
        requires(std::is_nothrow_default_constructible_v<T> && std::is_nothrow_destructible_v<T>)
    { return create(); }

    template <typename... Args>
        requires(std::is_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto try_create(Args&&... args) noexcept -> optional<unique_handle>
    {
        void* ptr = ::operator new(sizeof(T), std::nothrow);
        if (ptr == nullptr) [[unlikely]] { return optional<unique_handle>{}; }
        try {
            T* data_ptr = new(ptr) T(std::forward<Args>(args)...);
            return optional<unique_handle>::from_raw(data_ptr);
        } catch (...) {
            ::operator delete(ptr);
            return optional<unique_handle>{};
        }
    }

    template <typename... Args>
        requires(is_only_throw_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto try_create(Args&&... args) noexcept -> optional<unique_handle>
    {
        void* ptr{};
        try {
            ptr         = ::operator new(sizeof(T));
            T* data_ptr = new(ptr) T(T::create_or_throw(std::forward<Args>(args)...));
            return optional<unique_handle>::from_raw(data_ptr);
        } catch (...) {
            ::operator delete(ptr);
            return {};
        }
    }

    /**
     * @brief performs in place construction
     * @throws std::bad_alloc if the memory allocation fails
     *
     */
    template <typename... Args>
        requires(
            is_constructible_or_throw_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create_or_throw(Args&&... args) -> unique_handle
    {
        void* ptr = ::operator new(sizeof(T));
        try {
            if constexpr (std::is_constructible_v<T, Args...>) {
                return unique_handle{ new(ptr) T(std::forward<Args>(args)...) };
            } else {
                return unique_handle{ new(ptr) T(T::create_or_throw(std::forward<Args>(args)...)) };
            }
        } catch (...) {
            ::operator delete(ptr);
            throw;
        }
    }

    [[nodiscard]]
    static auto from_raw(T*& data_ptr) noexcept -> optional<unique_handle>
        requires(std::is_nothrow_destructible_v<T>)
    {
        return optional<unique_handle>::from_raw(data_ptr); //
    }

    [[nodiscard]]
    auto clone() const noexcept -> unique_handle
        requires(is_clonable<T> || std::is_nothrow_copy_constructible_v<T>)
    {
        assert(!null_after_move());
        void* ptr = ::operator new(sizeof(T), std::nothrow);
        if (ptr == nullptr) [[unlikely]] { std::terminate(); }
        T* data_ptr{};
        if constexpr (is_clonable<T>) {
            data_ptr = new(ptr) T(m_data_ptr->clone());
        } else {
            data_ptr = new(ptr) T(*m_data_ptr);
        }
        return unique_handle{ data_ptr };
    }

    [[nodiscard]] auto ptr() noexcept -> T* { return m_data_ptr; }
    [[nodiscard]] auto ptr() const noexcept -> T const* { return m_data_ptr; }

    [[nodiscard]]
    auto null_after_move() const noexcept -> bool
    { return m_data_ptr == nullptr; }

    [[nodiscard]]
    auto operator*() & noexcept -> T&
    {
        assert(!null_after_move());
        return *m_data_ptr;
    }

    [[nodiscard]]
    auto operator*() const& noexcept -> T const&
    {
        assert(!null_after_move());
        return *m_data_ptr;
    }

    [[nodiscard]]
    auto operator*() && noexcept -> T
    {
        assert(!null_after_move());
        return std::move(*m_data_ptr);
    }

    [[nodiscard]]
    auto operator*() const&& noexcept -> T
    {
        assert(!null_after_move());
        return std::move(*m_data_ptr);
    }

    /**
     * @brief calls T::operator->() if T has one otherwise return T*
     *
     */
    [[nodiscard]]
    auto operator->() noexcept
    {
        assert(!null_after_move());
        if constexpr (requires { m_data_ptr->operator->(); }) {
            return m_data_ptr->operator->();
        } else {
            return m_data_ptr;
        }
    }

    /**
     * @brief const version of operator->()
     * @note  Since pointer semantics has shallow constness, explicit conversion to const is needed.
     */
    [[nodiscard]]
    auto operator->() const noexcept
    {
        assert(!null_after_move());
        if constexpr (requires { std::as_const(*m_data_ptr).operator->(); }) {
            return std::as_const(*m_data_ptr).operator->();
        } else {
            return static_cast<T const*>(m_data_ptr);
        }
    }

    [[nodiscard]] auto value() & noexcept -> T& { return **this; }
    [[nodiscard]] auto value() const& noexcept -> T const& { return **this; }
    [[nodiscard]] auto value() && noexcept -> T { return std::move(**this); }
    [[nodiscard]] auto value() const&& noexcept -> T { return **this; }

    /**
     * @brief Performs chained unwraping if T also has unwrap otherwise returns `T&`.
     * @warning unchecked
     * @return `decltype(auto)`
     * @note Since pointer semantics has shallow constness, explicit conversion to const is needed
     * when `self` is const, std::forward_like is used to preserve the constness and value catogory.
     * @note Because of `decltype(auto)` type deduction, if `T::unwrap()` returns an r-value the
     * return type of this function also becomes an r-value which weakens the invariant. To prevent
     * this an explict static_cast to l-value can be performed which will prevent compilation if
     * T::unwrap() returns r-value.
     * @todo A version with a stronger invariant that returns
     * `static_cast<decltype(m_data_ptr->unwrap())&>(m_data_ptr->unwrap())` or a forwarding
     * reference `auto&&`.
     */
    [[nodiscard]]
    auto unwrap(this auto&& self) noexcept -> decltype(auto)
    {
        using Self = decltype(self);
        assert(!self.null_after_move());
        if constexpr (requires { std::forward_like<Self>(*self.m_data_ptr).unwrap(); }) {
            return std::forward_like<Self>(*self.m_data_ptr).unwrap();
        } else {
            return std::forward_like<Self>(*self.m_data_ptr);
        }
    }

    /**
     * @brief Overloads for r-values returns (moves) `T` by value instead of a reference to a
     * temporary. This is specificially to prevent a dangling if result is stored in `T const&`.
     * reference
     * @returns `T`
     */
    [[nodiscard]]
    auto unwrap(this auto&& self) noexcept -> T
        requires(
            std::is_rvalue_reference_v<decltype(self)> && //
            !requires { std::forward_like<decltype(self)>(*self.m_data_ptr).unwrap(); })
    {
        assert(!self.null_after_move());
        return std::move(*self.m_data_ptr);
    }

    [[nodiscard]]
    auto unwrap(this auto const&& self) noexcept -> T
        requires(!requires { std::forward_like<decltype(self)>(*self.m_data_ptr).unwrap(); })
    {
        assert(!self.null_after_move());
        return *self.m_data_ptr;
    }

    auto eject() noexcept -> T
    {
        assert(!null_after_move());
        auto data = std::move(*m_data_ptr);
        std::destroy_at(m_data_ptr);
        ::operator delete(m_data_ptr);
        m_data_ptr = nullptr;
        return data;
    }

private:
    explicit unique_handle(T* data_ptr) noexcept
        : m_data_ptr(data_ptr)
    {
    }

public:
    unique_handle(const unique_handle&)                    = delete;
    auto operator=(const unique_handle&) -> unique_handle& = delete;

    unique_handle(unique_handle&& src) noexcept
        : m_data_ptr(std::exchange(src.m_data_ptr, nullptr))
    {
    }

    auto operator=(unique_handle&& src) noexcept -> unique_handle&
    {
        if (this == std::addressof(src)) [[unlikely]] { return *this; }
        if (m_data_ptr != nullptr) //
        {
            std::destroy_at(m_data_ptr);
            ::operator delete(m_data_ptr);
        }
        m_data_ptr = std::exchange(src.m_data_ptr, nullptr);
        return *this;
    }

    ~unique_handle() noexcept
    {
        if (m_data_ptr == nullptr) { return; }
        std::destroy_at(m_data_ptr);
        ::operator delete(m_data_ptr);
    }

private:
    T* m_data_ptr;
};

template <typename T>
class optional<unique_handle<T>>
{
public:
    using value_type     = unique_handle<T>;
    using iterator       = unique_handle<T>*;
    using const_iterator = unique_handle<T> const*;

    optional() noexcept
        : m_data(nullptr)
    {
    }

    explicit optional(unique_handle<T>& data) noexcept
        : m_data(std::move(data))
    {
    }

    explicit optional(unique_handle<T>&& data) noexcept
        : m_data(std::move(data))
    {
    }

    [[nodiscard]] static auto empty() noexcept -> optional { return optional{}; }

    template <typename... Args>
        requires(std::is_nothrow_constructible_v<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create(Args&&... args) noexcept -> optional
    {
        void* ptr = ::operator new(sizeof(T), std::nothrow);
        if (ptr == nullptr) [[unlikely]] { std::terminate(); }
        T* data_ptr = new(ptr) T(std::forward<Args>(args)...);
        return optional{ data_ptr };
    }

    template <typename... Args>
        requires(is_only_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create(Args&&... args) noexcept -> optional
    {
        void* ptr = ::operator new(sizeof(T), std::nothrow);
        if (ptr == nullptr) [[unlikely]] { std::terminate(); }
        T* data_ptr = new(ptr) T(T::create(std::forward<Args>(args)...));
        return optional{ data_ptr };
    }

    template <typename... Args>
        requires(
            is_constructible_or_throw_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    [[nodiscard]]
    static auto create_or_throw(Args&&... args) -> optional
    {
        void* ptr = ::operator new(sizeof(T));
        try {
            if constexpr (std::is_constructible_v<T, Args...>) {
                return optional{ new(ptr) T(std::forward<Args>(args)...) };
            } else {
                return optional{ new(ptr) T(T::create_or_throw(std::forward<Args>(args)...)) };
            }
        } catch (...) {
            ::operator delete(ptr);
            throw;
        }
    }

    [[nodiscard]]
    static auto from_raw(T*& data_ptr) noexcept -> optional
        requires(std::is_nothrow_destructible_v<T>)
    {
        return optional{ std::exchange(data_ptr, nullptr) }; //
    }

    [[nodiscard]] explicit operator bool() const noexcept { return m_data.m_data_ptr != nullptr; }

    [[nodiscard]] auto has_value() const noexcept -> bool { return m_data.m_data_ptr != nullptr; }

    [[nodiscard]] auto is_empty() const noexcept -> bool { return m_data.m_data_ptr == nullptr; }

    [[nodiscard]]
    auto begin() noexcept -> iterator
    { return has_value() ? std::addressof(m_data) : nullptr; }

    [[nodiscard]]
    auto begin() const noexcept -> const_iterator
    { return has_value() ? std::addressof(m_data) : nullptr; }

    [[nodiscard]] auto end() noexcept -> iterator { return begin() + has_value(); }
    [[nodiscard]] auto end() const noexcept -> const_iterator { return begin() + has_value(); }

    [[nodiscard]]
    auto operator*() & noexcept -> unique_handle<T>&
    {
        assert(has_value());
        return m_data;
    }

    [[nodiscard]]
    auto operator*() const& noexcept -> unique_handle<T> const&
    {
        assert(has_value());
        return m_data;
    }

    [[nodiscard]]
    auto operator*() && noexcept -> unique_handle<T>&&
    {
        assert(has_value());
        return std::move(m_data);
    }

    [[nodiscard]]
    auto operator*() const&& noexcept -> unique_handle<T> const&&
    {
        assert(has_value());
        return std::move(m_data);
    }

    [[nodiscard]] auto operator->() & noexcept { return m_data.operator->(); }
    [[nodiscard]] auto operator->() const& noexcept { return m_data.operator->(); }

    auto operator->() && noexcept      = delete;
    auto operator->() const&& noexcept = delete;

    [[nodiscard]]
    auto value() & noexcept -> unique_handle<T>&
    {
        assert(has_value());
        return m_data;
    }

    [[nodiscard]]
    auto value() const& noexcept -> unique_handle<T> const&
    {
        assert(has_value());
        return m_data;
    }

    [[nodiscard]]
    auto value() && noexcept -> unique_handle<T>&&
    {
        assert(has_value());
        return std::move(m_data);
    }

    [[nodiscard]]
    auto value() const&& noexcept -> unique_handle<T> const&&
    {
        assert(has_value());
        return std::move(m_data);
    }

    [[nodiscard, deprecated("use unwrap")]]
    auto deref() & noexcept -> T&
    {
        assert(has_value());
        return m_data.value();
    }

    [[nodiscard, deprecated("use unwrap")]]
    auto deref() const& noexcept -> T const&
    {
        assert(has_value());
        return m_data.value();
    }

    [[nodiscard, deprecated("use unwrap")]]
    auto deref() && noexcept -> T&&
    {
        assert(has_value());
        return std::move(m_data.value());
    }

    [[nodiscard, deprecated("use unwrap")]]
    auto deref() const&& noexcept -> T const&&
    {
        assert(has_value());
        return std::move(m_data.value());
    }

    [[nodiscard]] auto unwrap() & noexcept -> decltype(auto) { return m_data.unwrap(); }
    [[nodiscard]] auto unwrap() const& noexcept -> decltype(auto) { return m_data.unwrap(); }

    auto unwrap() &&      = delete;
    auto unwrap() const&& = delete;

    void reset() noexcept
    {
        if (is_empty()) { return; }
        std::destroy_at(m_data.m_data_ptr);
        ::operator delete(m_data.m_data_ptr);
        m_data.m_data_ptr = nullptr;
    }

    [[nodiscard]]
    auto as_ref() & noexcept -> optional<unique_handle<T>&>
    {
        if (is_empty()) { return optional<unique_handle<T>&>{}; }
        return optional<unique_handle<T>&>{ m_data };
    }

    [[nodiscard]]
    auto as_ref() const& noexcept -> optional<unique_handle<T> const&>
    {
        if (is_empty()) { return optional<unique_handle<T> const&>{}; }
        return optional<unique_handle<T> const&>{ m_data };
    }

    auto as_ref() &&      = delete;
    auto as_ref() const&& = delete;

    [[nodiscard]] auto as_const_ref() const& noexcept { return as_ref(); }

    auto as_const_ref() &&      = delete;
    auto as_const_ref() const&& = delete;

    [[nodiscard]]
    auto as_deref(this auto&& self) noexcept
    {
        if (self.is_empty()) { return optional<decltype(self.unwrap())>{}; }
        return opt::as_ref(self.unwrap());
    }

    auto as_deref() &&      = delete;
    auto as_deref() const&& = delete;

    [[nodiscard]] auto as_const_deref() const& noexcept { return as_deref(); }

    auto as_const_deref() &&      = delete;
    auto as_const_deref() const&& = delete;

    auto eject() noexcept -> optional<unique_handle<T>>
    {
        if (is_empty()) { return optional<unique_handle<T>>{}; }
        T* data_ptr = std::exchange(m_data.m_data_ptr, nullptr);
        return optional{ data_ptr };
    }

    auto eject_deref() noexcept -> optional<T>
    {
        if (is_empty()) { return optional<T>{}; }
        return optional<T>{ m_data.eject() };
    }

    auto emplace(this auto& self, unique_handle<T> data) noexcept -> T&
    {
        auto& data_ptr = self.m_data.m_data_ptr;
        if (self.has_value()) {
            std::destroy_at(data_ptr);
            ::operator delete(data_ptr);
        }
        data_ptr = std::exchange(data.m_data_ptr, nullptr);
        return self.deref();
    }

    template <typename... Args>
        requires(
            is_nothrow_constructible_or_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    auto emplace(this auto& self, Args&&... args) noexcept -> T&
    {
        auto& data_ptr = self.m_data.m_data_ptr;
        if (data_ptr == nullptr) {
            data_ptr = static_cast<T*>(::operator new(sizeof(T), std::nothrow));
            if (data_ptr == nullptr) [[unlikely]] { std::terminate(); }
        } else {
            std::destroy_at(data_ptr);
        }
        if constexpr (std::is_nothrow_constructible_v<T, Args...>) {
            return *new(data_ptr) T(std::forward<Args>(args)...);
        } else {
            return *new(data_ptr) T(T::create(std::forward<Args>(args)...));
        }
    }

    template <typename... Args>
        requires(
            is_constructible_or_throw_creatable<T, Args...> && std::is_nothrow_destructible_v<T>)
    auto emplace_or_throw(this auto& self, Args&&... args) -> T&
    {
        auto& data_ptr = self.m_data.m_data_ptr;
        if (self.is_empty()) {
            data_ptr = static_cast<T*>(::operator new(sizeof(T)));
        } else {
            std::destroy_at(data_ptr);
        }
        try {
            if constexpr (std::is_constructible_v<T, Args...>) {
                return *new(data_ptr) T(std::forward<Args>(args)...);
            } else {
                return *new(data_ptr) T(T::create_or_throw(std::forward<Args>(args)...));
            }
        } catch (...) {
            ::operator delete(data_ptr);
            throw;
        }
    }

private:
    explicit optional(T* data_ptr) noexcept
        : m_data(data_ptr)
    {
    }

    unique_handle<T> m_data;
};

template <typename T>
optional(unique_handle<T>&) -> optional<unique_handle<T>>;

template <typename T>
optional(unique_handle<T>&&) -> optional<unique_handle<T>>;