#pragma once

#include "details.hpp"
#include "utils/optional.hpp"
#include "utils/traits.hpp"

#include <cassert>
#include <cstddef>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

template <typename T, std::size_t N>
    requires(N > 0)
class inplace_queue
{
public:
    using value_type = T;
    using index_type = details::circular_index<N>;

    [[nodiscard]]
    static auto create() noexcept -> inplace_queue
        requires(std::is_nothrow_destructible_v<T> && std::is_nothrow_move_constructible_v<T>)
    { return {}; }

    [[nodiscard]] auto size() const noexcept -> std::size_t { return m_size; }

    [[nodiscard]] auto is_empty() const noexcept -> bool { return m_size == 0; }

    [[nodiscard]] auto is_full() const noexcept -> bool { return m_size == N; }

    [[nodiscard]]
    auto operator[](std::size_t index) & noexcept -> T&
    {
        index_type i = m_beg.next() + index;
        return m_data[i.unwrap()]; // NOLINT
    }

    [[nodiscard]]
    auto operator[](std::size_t index) const& noexcept -> T const&
    {
        index_type i = m_beg.next() + index;
        return m_data[i.unwrap()]; // NOLINT
    }

    [[nodiscard]]
    auto operator[](std::size_t index) && noexcept -> T&&
    {
        index_type i = m_beg.next() + index;
        return std::move(m_data[i.unwrap()]); // NOLINT
    }

    [[nodiscard]]
    auto operator[](std::size_t index) const&& noexcept -> T const&&
    {
        index_type i = m_beg.next() + index;
        return std::move(m_data[i.unwrap()]); // NOLINT
    }

    [[nodiscard]]
    auto at(this auto& self, std::size_t index) noexcept -> optional<T&>
    {
        if (index >= self.size()) { return {}; }
        return self[index];
    }

    [[nodiscard]]
    auto at(this const auto& self, std::size_t index) noexcept -> optional<T const&>
    {
        if (index >= self.size()) { return {}; }
        return self[index];
    }

    auto at(std::size_t) &&      = delete;
    auto at(std::size_t) const&& = delete;

    [[nodiscard]] auto unchecked_front(this auto& self) noexcept -> T& { return self[0]; }

    [[nodiscard]]
    auto unchecked_front(this const auto& self) noexcept -> T const&
    { return self[0]; }

    [[nodiscard]]
    auto unchecked_back(this auto& self) noexcept -> T&
    { return self[self.m_size - 1]; }

    [[nodiscard]]
    auto unchecked_back(this const auto& self) noexcept -> T const&
    { return self[self.m_size - 1]; }

    [[nodiscard]]
    auto front() & noexcept -> optional<T&>
    {
        if (is_empty()) { return {}; }
        return optional<T&>{ unchecked_front() };
    }

    [[nodiscard]]
    auto front() const& noexcept -> optional<T const&>
    {
        if (is_empty()) { return {}; }
        return optional<T const&>{ unchecked_front() };
    }

    auto front() &&      = delete;
    auto front() const&& = delete;

    [[nodiscard]]
    auto back() & noexcept -> optional<T&>
    {
        if (is_empty()) { return {}; }
        return optional<T&>{ unchecked_back() };
    }

    [[nodiscard]]
    auto back() const& noexcept -> optional<T const&>
    {
        if (is_empty()) { return {}; }
        return optional<T const&>{ unchecked_back() };
    }

    auto back() &&      = delete;
    auto back() const&& = delete;

    template <typename... Args>
    auto unchecked_emplace_back(Args&&... args)
        noexcept(std::is_nothrow_constructible_v<T, Args...> || is_creatable<T, Args...>) -> T&
    {
        assert(!is_full());
        T* elm_ptr = unchecked_construct_at(m_end.unwrap(), std::forward<Args>(args)...);
        ++m_size;
        ++m_end;
        return *elm_ptr;
    }

    template <typename... Args>
    auto unchecked_emplace_front(Args&&... args)
        noexcept(std::is_nothrow_constructible_v<T, Args...> || is_creatable<T, Args...>) -> T&
    {
        assert(!is_full());
        T* elm_ptr = unchecked_construct_at(m_beg.unwrap(), std::forward<Args>(args)...);
        --m_beg;
        ++m_size;
        return *elm_ptr;
    }

    auto unchecked_pop_back() noexcept -> T
    {
        assert(!is_empty());
        --m_end;
        --m_size;
        return unchecked_destroy_at(m_end.unwrap());
    }

    auto unchecked_pop_front() noexcept -> T
    {
        assert(!is_empty());
        ++m_beg;
        --m_size;
        return unchecked_destroy_at(m_beg.unwrap());
    }

    template <typename... Args>
        requires(std::is_nothrow_constructible_v<T, Args...> || is_creatable<T, Args...>)
    auto emplace_back(Args&&... args) noexcept -> optional<T&>
    {
        if (is_full()) { return {}; }
        return optional<T&>{ unchecked_emplace_back(std::forward<Args>(args)...) };
    }

    template <typename... Args>
        requires(std::is_nothrow_constructible_v<T, Args...> || is_creatable<T, Args...>)
    auto emplace_front(Args&&... args) noexcept -> optional<T&>
    {
        if (is_full()) { return {}; }
        return optional<T&>{ unchecked_emplace_front(std::forward<Args>(args)...) };
    }

    auto push_back(const T& elm) noexcept -> optional<T&> { return emplace_back(elm); }
    auto push_back(T&& elm) noexcept -> optional<T&> { return emplace_back(std::move(elm)); }

    auto push_front(const T& elm) noexcept -> optional<T&> { return emplace_front(elm); }
    auto push_front(T&& elm) noexcept -> optional<T&> { return emplace_front(std::move(elm)); }

    auto pop_back() noexcept -> optional<T>
    {
        if (is_empty()) { return {}; }
        return optional{ unchecked_pop_back() };
    }

    auto pop_front() noexcept -> optional<T>
    {
        if (is_empty()) { return {}; }
        return optional{ unchecked_pop_front() };
    }

    void clear() noexcept
    {
        uninit_clear();
        m_size = 0;
        m_beg  = index_type{ 0 };
        m_end  = index_type{ 1 };
    }

private:
    template <typename... Args>
        requires(std::is_constructible_v<T, Args...>)
    auto unchecked_construct_at(std::size_t index, Args&&... args)
        noexcept(std::is_nothrow_constructible_v<T, Args...>) -> T*
    {
        return std::construct_at(
            std::addressof(m_data[index]), // NOLINT
            std::forward<Args>(args)...);
    }

    template <typename... Args>
        requires(is_creatable<T, Args...> && !std::is_constructible_v<T, Args...>)
    auto unchecked_construct_at(std::size_t index, Args&&... args) noexcept -> T*
    {
        return std::construct_at(
            std::addressof(m_data[index]), // NOLINT
            T::create(std::forward<Args>(args)...));
    }

    auto unchecked_destroy_at(std::size_t index) noexcept -> T
    {
        auto last = std::move(m_data[index]);           // NOLINT
        std::destroy_at(std::addressof(m_data[index])); // NOLINT
        return last;
    }

    void uninit_clear() noexcept
    {
        for (auto i : //
             std::ranges::views::indices(m_size))
        {
            auto index = (m_beg.next() + i).unwrap();
            std::destroy_at(std::addressof(m_data[index])); // NOLINT
        }
    }

    inplace_queue() noexcept {};

public:
    inplace_queue(const inplace_queue&) = delete;

    auto operator=(const inplace_queue&) -> inplace_queue& = delete;

    inplace_queue(inplace_queue&& src) noexcept
        : m_beg(src.m_beg), m_end(src.m_end), m_size(src.m_size)
    {
        auto& self = *this;
        for (auto i : //
             std::ranges::views::indices(m_size))
        {
            std::construct_at(std::addressof(self[i]), std::move(src[i]));
        }
        src.clear();
    }

    auto operator=(inplace_queue&& src) noexcept -> inplace_queue&
    {
        if (this == std::addressof(src)) { return *this; }
        auto& self = *this;
        uninit_clear();
        m_beg  = src.m_beg;
        m_end  = src.m_end;
        m_size = src.m_size;
        for (auto i : //
             std::ranges::views::indices(m_size))
        {
            std::construct_at(std::addressof(self[i]), std::move(src[i]));
        }
        src.clear();
        return *this;
    }

    ~inplace_queue() noexcept { uninit_clear(); }

private:
    index_type m_beg{ 0 };
    index_type m_end{ 1 };
    std::size_t m_size = 0;
    union { T m_data[N]; };
};
