#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include <ka/common/fixed.hpp>
#include <ka/geometry_types/Vec2.hpp>

namespace ka
{

enum class WkbResult
{
    Success,
    WrongEndianess,
    WrongGeometryType,
    OpenRing,
    Invalid,
    BadAllooc,
};

[[nodiscard]] WkbResult read_multi_polygon_wkb(
    std::span<const std::byte> data,
    std::vector<Vec2f64> & points,
    std::vector<u32> & ring_sizes,
    std::vector<u32> & polygon_sizes,
    std::vector<u32> & multi_polygon_sizes) noexcept;

} // namespace ka
