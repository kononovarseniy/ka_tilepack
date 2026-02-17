#pragma once

#include <vector>

#include <ka/tilecut/HotPixelCollector.hpp>
#include <ka/tilepack/core/geometry.hpp>
#include <ka/tilepack/core/grid.hpp>

namespace ka
{

class SnapPolygons final
{
public:
    [[nodiscard]] std::span<const MultiPolygon<Vec2s64>> snap(
        const LevelGrid & grid,
        const std::span<const MultiPolygon<Vec2f64>> input);

private:
    std::vector<Vec2s64> vertices_;
    std::vector<size_t> ring_sizes_;
    std::vector<size_t> poylgon_sizes_;
    std::vector<size_t> multi_polygon_sizes_;

    MultiPolygonBuffers<Vec2s64> result_;
    HotPixelCollector hot_pixel_collector_;
};

} // namespace ka
