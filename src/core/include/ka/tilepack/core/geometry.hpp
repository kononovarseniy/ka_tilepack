#pragma once

#include <concepts>
#include <ranges>
#include <tuple>
#include <vector>

#include <ka/common/assert.hpp>
#include <ka/common/cast.hpp>

namespace ka
{

template <typename T, typename Level>
concept NestableIn = requires(const std::span<const T> nested) { Level { nested }; };

namespace detail
{

template <typename... Levels>
struct NestableImpl : std::false_type
{
};

template <typename FirstLevel, typename SecondLevel>
    requires NestableIn<FirstLevel, SecondLevel>
struct NestableImpl<FirstLevel, SecondLevel> : std::true_type
{
};

template <typename FirstLevel, typename SecondLevel, typename... Levels>
    requires NestableIn<FirstLevel, SecondLevel>
struct NestableImpl<FirstLevel, SecondLevel, Levels...> : NestableImpl<SecondLevel, Levels...>
{
};

} // namespace detail

template <typename T, typename... Levels>
concept Nestable = detail::NestableImpl<T, Levels...>::value;

template <typename T, typename... Levels>
    requires Nestable<T, Levels...>
class NestedBuffers
{
public:
    template <std::ranges::input_range... Rs>
        requires(
            sizeof...(Rs) == sizeof...(Levels) && (std::convertible_to<std::ranges::range_value_t<Rs>, size_t> && ...))
    void assign(std::vector<T> && items, Rs &&... sizes)
    {
        items_ = std::move(items);
        assign_impl(std::index_sequence_for<Levels...> {}, std::forward<Rs>(sizes)...);
    }

    [[nodiscard]] std::vector<T> clear() noexcept
    {
        std::apply(
            [](auto &... levels)
            {
                (levels.clear(), ...);
            },
            levels_);
        return std::exchange(items_, {});
    }

public:
    [[nodiscard]] auto objects() const noexcept
    {
        return std::span { std::get<sizeof...(Levels) - 1>(levels_) };
    }

private:
    template <size_t... I, std::ranges::input_range... Rs>
    void assign_impl(std::index_sequence<I...>, Rs &&... sizes)
    {
        (assign_level<I>(sizes), ...);
    }

    template <size_t index, std::ranges::input_range Rs>
    void assign_level(Rs && sizes)
    {
        const auto & nested = [this]
        {
            if constexpr (index == 0)
            {
                return std::span { items_ };
            }
            else
            {
                return std::span { std::get<index - 1>(levels_) };
            }
        }();

        auto & level = std::get<index>(levels_);
        size_t offset = 0;
        for (const auto size : sizes)
        {
            AR_PRE(offset <= nested.size());
            const auto casted_size = exact_cast<size_t>(size);
            AR_PRE(offset + casted_size <= nested.size());
            level.emplace_back(nested.subspan(offset, casted_size));
            offset += casted_size;
        }
    }

private:
    std::vector<T> items_;
    std::tuple<std::vector<Levels>...> levels_;
};

template <typename Vertex>
struct Ring final
{
    std::span<const Vertex> vertices;
};

template <typename Vertex>
struct Polygon final
{
    std::span<const Ring<Vertex>> rings;
};

template <typename Vertex>
struct MultiPolygon final
{
    std::span<const Polygon<Vertex>> polygons;
};

template <typename Vertex>
struct MultiPolygonBuffers final : NestedBuffers<Vertex, Ring<Vertex>, Polygon<Vertex>, MultiPolygon<Vertex>>
{
};

} // namespace ka
