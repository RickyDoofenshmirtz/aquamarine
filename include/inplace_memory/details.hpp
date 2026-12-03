#pragma once

#include <cstddef>

namespace details {
    template <std::size_t N>
        requires(N > 0)
    class circular_index
    {
    public:
        constexpr circular_index() noexcept = default;

        explicit constexpr circular_index(std::size_t index) noexcept
            : m_index(index % N)
        {
        }

        [[nodiscard]] static constexpr auto zero() noexcept -> circular_index { return {}; }

        [[nodiscard]]
        static constexpr auto create(std::size_t index) noexcept -> circular_index
        {
            return circular_index{ index }; //
        }

        [[nodiscard]] constexpr auto operator*() const noexcept -> std::size_t { return m_index; }

        [[nodiscard]] constexpr auto unwrap() const noexcept -> std::size_t { return m_index; }

        [[nodiscard]] explicit constexpr operator std::size_t() const noexcept { return m_index; }

        constexpr void reset() noexcept { m_index = 0; }

        constexpr auto operator=(std::size_t i) noexcept -> circular_index&
        {
            m_index = i % N;
            return *this;
        }

        constexpr auto operator++() noexcept -> circular_index&
        {
            if (++m_index == N) { m_index = 0; }
            return *this;
        }

        constexpr auto operator--() noexcept -> circular_index&
        {
            m_index = (m_index == 0) ? N - 1 : m_index - 1;
            return *this;
        }

        constexpr auto operator++(this auto&& self, int) noexcept -> circular_index
        {
            auto old = self;
            ++self;
            return old;
        }

        constexpr auto operator--(this auto&& self, int) noexcept -> circular_index
        {
            auto old = self;
            --self;
            return old;
        }

        [[nodiscard]]
        constexpr auto next() const noexcept -> circular_index
        {
            auto elm = *this;
            return ++elm;
        }

        [[nodiscard]]
        constexpr auto prev() const noexcept -> circular_index
        {
            auto elm = *this;
            return --elm;
        }

        [[nodiscard]]
        constexpr auto operator+(std::size_t i) const noexcept -> circular_index
        {
            i %= N;
            if (i < N - m_index) { return circular_index{ m_index + i }; }
            return circular_index{ i - (N - m_index) };
        }

        [[nodiscard]]
        constexpr auto operator-(std::size_t i) const noexcept -> circular_index
        {
            i %= N;
            if (i <= m_index) { return circular_index{ m_index - i }; }
            return circular_index{ N - (i - m_index) };
        }

        constexpr auto operator+=(this auto& self, std::size_t i) noexcept -> circular_index&
        {
            return self = self + i; //
        }

        constexpr auto operator-=(this auto& self, std::size_t i) noexcept -> circular_index&
        {
            return self = self - i; //
        }

        [[nodiscard]]
        friend constexpr auto operator+(circular_index a, circular_index b) noexcept
            -> circular_index
        {
            return a + b.m_index; //
        }

        [[nodiscard]]
        friend constexpr auto operator-(circular_index a, circular_index b) noexcept
            -> circular_index
        {
            return a - b.m_index; //
        }

        constexpr auto operator+=(this auto& self, circular_index i) noexcept -> circular_index&
        {
            return self = self + i; //
        }

        constexpr auto operator-=(this auto& self, circular_index i) noexcept -> circular_index&
        {
            return self = self - i; //
        }

        constexpr auto operator<=>(const circular_index&) const noexcept -> bool = default;

    private:
        std::size_t m_index{};
    };
} // namespace details