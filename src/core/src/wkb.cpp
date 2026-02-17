
#include <bit>
#include <cstddef>
#include <cstring>
#include <new>
#include <optional>
#include <span>
#include <vector>

#include <ka/common/cast.hpp>
#include <ka/common/fixed.hpp>
#include <ka/geometry_types/Vec2.hpp>
#include <ka/tilepack/core/wkb.hpp>

namespace ka
{

inline namespace
{

enum class WkbGeometryType : u32
{
    Polygon = 3,
    MultiPolygon = 6,

    HasSRID = 0x20000000,
};

[[nodiscard]] WkbResult read_wkb_header(std::span<const std::byte> & data, WkbGeometryType & geometry_type) noexcept
{
    if (data.size() < sizeof(u8) + sizeof(WkbGeometryType))
    {
        return WkbResult::Invalid;
    }
    const auto endiannes = std::bit_cast<u8>(data.front()) == 0 ? std::endian::big : std::endian::little;
    if (endiannes != std::endian::native)
    {
        return WkbResult::WrongEndianess;
    }
    std::memcpy(&geometry_type, data.data() + 1, sizeof(WkbGeometryType));
    data = data.subspan(sizeof(u8) + sizeof(WkbGeometryType));

    constexpr auto srid_flag = static_cast<u32>(WkbGeometryType::HasSRID);
    if (static_cast<u32>(geometry_type) & srid_flag)
    {
        if (data.size() < sizeof(u32))
        {
            return WkbResult::Invalid;
        }
        geometry_type = static_cast<WkbGeometryType>(static_cast<u32>(geometry_type) & ~srid_flag);
        // Ignoring SRID
        data = data.subspan(sizeof(u32));
    }

    return WkbResult::Success;
}

template <WkbGeometryType ValidGeometryType>
[[nodiscard]] WkbResult read_wkb_header(std::span<const std::byte> & data) noexcept
{
    WkbGeometryType geometry_type;
    if (const auto result = read_wkb_header(data, geometry_type); result != WkbResult::Success)
    {
        return result;
    }
    if (geometry_type != ValidGeometryType)
    {
        return WkbResult::Invalid;
    }
    return WkbResult::Success;
}

[[nodiscard]] WkbResult read_wkb_integer(std::span<const std::byte> & data, u32 & result) noexcept
{
    constexpr auto advance = sizeof(u32);
    if (data.size() < advance)
    {
        return WkbResult::Invalid;
    }
    std::memcpy(&result, data.data(), sizeof(u32));
    data = data.subspan(advance);
    return WkbResult::Success;
}

[[nodiscard]] WkbResult read_wkb_xy_points(std::span<const std::byte> & data, const std::span<Vec2f64> result) noexcept
{
    static_assert(offsetof(Vec2f64, x) == 0);
    static_assert(offsetof(Vec2f64, y) == sizeof(f64));
    static_assert(sizeof(Vec2f64) == sizeof(f64) * 2);

    if (data.size() < result.size_bytes())
    {
        return WkbResult::Invalid;
    }
    std::memcpy(result.data(), data.data(), result.size_bytes());
    data = data.subspan(result.size_bytes());
    return WkbResult::Success;
}

[[nodiscard]] WkbResult read_polygon_body(
    std::span<const std::byte> & data,
    std::vector<Vec2f64> & points,
    std::vector<u32> & ring_sizes,
    std::vector<u32> & polygon_sizes)
{
    u32 ring_count;
    if (const auto result = read_wkb_integer(data, ring_count); result != WkbResult::Success)
    {
        return result;
    }
    polygon_sizes.push_back(ring_count);
    ring_sizes.reserve(ring_sizes.size() + safe_cast<size_t>(ring_count));
    for (size_t ring_i = 0; ring_i < ring_count; ++ring_i)
    {
        u32 point_count;
        if (const auto result = read_wkb_integer(data, point_count); result != WkbResult::Success)
        {
            return result;
        }

        const auto offset = points.size();
        ring_sizes.push_back(point_count);
        points.resize(points.size() + safe_cast<size_t>(point_count));
        const auto points_span = std::span { points }.subspan(offset);
        if (const auto result = read_wkb_xy_points(data, points_span); result != WkbResult::Success)
        {
            return result;
        }
        if (!points.empty() && points_span.front() != points_span.back())
        {
            return WkbResult::OpenRing;
        }
    }
    return WkbResult::Success;
}

[[nodiscard]] WkbResult read_multi_polygon_body(
    std::span<const std::byte> & data,
    std::vector<Vec2f64> & points,
    std::vector<u32> & ring_sizes,
    std::vector<u32> & polygon_sizes,
    std::vector<u32> & multi_polygon_sizes)
{
    u32 polygon_count;
    if (const auto result = read_wkb_integer(data, polygon_count); result != WkbResult::Success)
    {
        return result;
    }
    multi_polygon_sizes.push_back(polygon_count);
    polygon_sizes.reserve(polygon_sizes.size() + safe_cast<size_t>(polygon_count));
    for (size_t polygon_i = 0; polygon_i < polygon_count; ++polygon_i)
    {
        if (const auto result = read_wkb_header<WkbGeometryType::Polygon>(data); result != WkbResult::Success)
        {
            return result;
        }
        if (const auto result = read_polygon_body(data, points, ring_sizes, polygon_sizes);
            result != WkbResult::Success)
        {
            return result;
        }
    }
    return WkbResult::Success;
}

} // namespace

WkbResult read_multi_polygon_wkb(
    std::span<const std::byte> data,
    std::vector<Vec2f64> & points,
    std::vector<u32> & ring_sizes,
    std::vector<u32> & polygon_sizes,
    std::vector<u32> & multi_polygon_sizes) noexcept
{
    const auto points_initial_size = points.size();
    const auto ring_sizes_initial_size = ring_sizes.size();
    const auto polygon_sizes_initial_size = polygon_sizes.size();
    const auto multi_polygon_sizes_initial_size = multi_polygon_sizes.size();

    const auto rollback = [&]
    {
        points.resize(points_initial_size);
        ring_sizes.resize(ring_sizes_initial_size);
        polygon_sizes.resize(polygon_sizes_initial_size);
        multi_polygon_sizes.resize(multi_polygon_sizes_initial_size);
    };

    WkbGeometryType geometry_type;
    if (const auto result = read_wkb_header(data, geometry_type); result != WkbResult::Success)
    {
        return result;
    }
    try
    {
        if (geometry_type == WkbGeometryType::Polygon)
        {
            if (const auto result = read_polygon_body(data, points, ring_sizes, polygon_sizes);
                result != WkbResult::Success)
            {
                rollback();
                return result;
            }
        }
        else if (geometry_type == WkbGeometryType::MultiPolygon)
        {
            if (const auto result =
                    read_multi_polygon_body(data, points, ring_sizes, polygon_sizes, multi_polygon_sizes);
                result != WkbResult::Success)
            {
                rollback();
                return result;
            }
        }
        else
        {
            return WkbResult::WrongGeometryType;
        }
    }
    catch (const std::bad_alloc & error)
    {
        rollback();
        return WkbResult::BadAllooc;
    }
    return WkbResult::Success;
}

} // namespace ka
