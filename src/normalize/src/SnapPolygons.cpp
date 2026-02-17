#include "SnapPolygons.hpp"

#include <iterator>
#include <utility>

#include <ka/common/assert.hpp>
#include <ka/tilecut/snap_round.hpp>

#include <tracy/Tracy.hpp>

namespace ka
{

std::span<const MultiPolygon<Vec2s64>> SnapPolygons::snap(
    const LevelGrid & grid,
    const std::span<const MultiPolygon<Vec2f64>> input)
{
    ZoneScopedN("snap_polygons");

    vertices_ = result_.clear();
    vertices_.clear();
    ring_sizes_.clear();
    poylgon_sizes_.clear();
    multi_polygon_sizes_.clear();

    for (const auto multi_polygon : input)
    {
        for (const auto polygon : multi_polygon.polygons)
        {
            for (const auto ring : polygon.rings)
            {
                hot_pixel_collector_.add_tile_snapped_polyline(grid, ring.vertices);
            }
        }

        const auto & hot_pixel_index = hot_pixel_collector_.build_index();

        for (const auto polygon : multi_polygon.polygons)
        {
            for (const auto ring : polygon.rings)
            {
                const auto old_size = vertices_.size();
                snap_round(grid, hot_pixel_index, ring.vertices, std::back_inserter(vertices_));
                ring_sizes_.push_back(vertices_.size() - old_size);
            }
            poylgon_sizes_.push_back(polygon.rings.size());
        }
        multi_polygon_sizes_.push_back(multi_polygon.polygons.size());

        hot_pixel_collector_.reset();
    }
    {
        ZoneScopedN("convert_snapped_polygons");
        result_.assign(std::move(vertices_), ring_sizes_, poylgon_sizes_, multi_polygon_sizes_);
    }

    return result_.objects();
}

} // namespace ka
