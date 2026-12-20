#pragma once

#include <concepts>
#include <type_traits>

template <typename T, typename... Args>
concept creatable = requires {
    { T::create(std::declval<Args>()...) } noexcept -> std::same_as<T>;
};

template <typename T, typename... Args>
constexpr bool is_creatable = creatable<T, Args...>;

template <typename T, typename... Args>
concept nothrow_constructible_or_creatable =
    std::is_nothrow_constructible_v<T, Args...> || is_creatable<T, Args...>;

template <typename T, typename... Args>
constexpr bool is_nothrow_constructible_or_creatable =
    nothrow_constructible_or_creatable<T, Args...>;

template <typename T, typename... Args>
concept only_creatable = is_creatable<T, Args...> && !std::is_nothrow_constructible_v<T, Args...>;

template <typename T, typename... Args>
constexpr bool is_only_creatable = only_creatable<T, Args...>;

template <typename T, typename... Args>
concept throw_creatable = requires {
    { T::create_or_throw(std::declval<Args>()...) } -> std::same_as<T>;
};

template <typename T, typename... Args>
constexpr bool is_throw_creatable = throw_creatable<T, Args...>;

template <typename T, typename... Args>
concept is_constructible_or_throw_creatable =
    std::is_constructible_v<T, Args...> || is_throw_creatable<T, Args...>;

template <typename T, typename... Args>
concept is_only_throw_creatable =
    is_throw_creatable<T, Args...> && !std::is_constructible_v<T, Args...>;

template <typename T>
concept clonable = requires(T const& t) {
    { t.clone() } noexcept -> std::same_as<T>;
};

template <typename T>
constexpr bool is_clonable = clonable<T>;

template <typename T>
concept lvalue_ref = std::is_lvalue_reference_v<T>;

template <typename T>
concept const_lvalue_ref =
    std::is_lvalue_reference_v<T> && std::is_const_v<std::remove_reference_t<T>>;

template <typename T>
concept dereferenceable = requires(T& elm) {
    { elm.deref() } noexcept -> lvalue_ref;
};

template <typename T>
constexpr bool is_dereferenceable = dereferenceable<T>;

template <typename T>
concept const_dereferenceable = requires(T const& elm) {
    { elm.deref() } noexcept -> const_lvalue_ref;
};

template <typename T>
constexpr bool is_const_dereferenceable = const_dereferenceable<T>;