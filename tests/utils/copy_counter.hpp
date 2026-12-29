#ifndef COPY_COUNTER_HPP
#define COPY_COUNTER_HPP

#include <cstddef>
#include <format>
#include <memory>
#include <tuple>
#include <type_traits>

namespace test_utils {
    struct copy_stats;
    class copy_counter;
}

struct test_utils::copy_stats
{
    std::size_t n_default_constructs;
    std::size_t n_factory_constructs;
    std::size_t n_copies;
    std::size_t n_moves;
    std::size_t n_destroys;

    auto reset() noexcept -> copy_stats
    {
        auto old_stats       = *this;
        n_default_constructs = 0;
        n_factory_constructs = 0;
        n_copies             = 0;
        n_moves              = 0;
        n_destroys           = 0;
        return old_stats;
    }

    [[nodiscard]]
    auto formated_stats() noexcept
    {
        return std::tuple{ std::format("default_constructs = {}", n_default_constructs),
                           std::format("factory_constructs = {}", n_factory_constructs),
                           std::format("copies = {}", n_copies),
                           std::format("moves = {}", n_moves),
                           std::format("destroys = {}", n_destroys) };
    }
};

static_assert(std::is_trivially_default_constructible_v<test_utils::copy_stats>);

class test_utils::copy_counter
{
public:
    copy_counter() noexcept { ++m_stats.n_default_constructs; }

    copy_counter(copy_counter const&) { ++m_stats.n_copies; }    // NOLINT
    copy_counter(copy_counter&&) noexcept { ++m_stats.n_moves; } // NOLINT

    auto operator=(copy_counter const& src) -> copy_counter&
    {
        if (this == std::addressof(src)) { return *this; }
        ++m_stats.n_copies;
        return *this;
    }

    auto operator=(copy_counter&& src) noexcept -> copy_counter&
    {
        if (this == std::addressof(src)) { return *this; }
        ++m_stats.n_moves;
        return *this;
    }

    ~copy_counter() { ++m_stats.n_destroys; }

    [[nodiscard]]
    static auto create([[maybe_unused]] auto&&... args) noexcept -> copy_counter
    {
        ++m_stats.n_factory_constructs;
        copy_counter elm{};
        --m_stats.n_default_constructs;
        return elm;
    }

    [[nodiscard]] static auto stats() noexcept -> copy_stats { return m_stats; }
    [[nodiscard]] static auto formated_stats() noexcept { return m_stats.formated_stats(); }

    static auto reset() noexcept -> copy_stats { return m_stats.reset(); }

private:
    inline static copy_stats m_stats;
};

#endif