#pragma once

#include <concepts>
#include <iterator>
#include <type_traits>

template <typename T, typename... Args>
concept is_creatable = requires {
    { T::create(std::declval<Args>()...) } noexcept -> std::same_as<T>;
};

template <typename T, typename... Args>
concept is_nothrow_constructible_or_creatable =
    std::is_nothrow_constructible_v<T, Args...> || is_creatable<T, Args...>;

template <typename T, typename... Args>
concept is_only_creatable =
    is_creatable<T, Args...> && !std::is_nothrow_constructible_v<T, Args...>;

template <typename T, typename... Args>
concept is_throw_creatable = requires {
    { T::create_or_throw(std::declval<Args>()...) } -> std::same_as<T>;
};

template <typename T, typename... Args>
concept is_constructible_or_throw_creatable =
    std::is_constructible_v<T, Args...> || is_throw_creatable<T, Args...>;

template <typename T, typename... Args>
concept is_only_throw_creatable =
    is_throw_creatable<T, Args...> && !std::is_constructible_v<T, Args...>;

template <typename T>
concept is_clonable = requires(T const& t) {
    { t.clone() } noexcept -> std::same_as<T>;
};

template <typename T>
concept is_dereferenceable = requires(T elm) {
    { *elm } noexcept -> std::same_as<std::iter_reference_t<T>>;
    { elm.operator->() } noexcept -> std::same_as<std::add_pointer_t<std::iter_value_t<T>>>;
};