#include <ka/common/cast.hpp>
#include <ka/tilepack/core/generated/grid_parameters.hpp>
#include <ka/tilepack/core/make_grid.hpp>

namespace ka
{

std::optional<LevelGrid> make_grid(const int tile_z, const int coarse_bits) noexcept
{
    const auto tile_size_exponent = 15 - coarse_bits;
    const auto world_size_exponent = tile_size_exponent + tile_z;

    const auto exponent_for_nearest_rounding = world_size_exponent + 1;
    if (tile_size_exponent < 0 || exponent_for_nearest_rounding < 0 || tile_size_exponent > 15 ||
        exact_cast<size_t>(exponent_for_nearest_rounding) >= g_predefined_epsg_3857_grids.size())
    {
        return std::nullopt;
    }
    auto grid_parameters = g_predefined_epsg_3857_grids[exponent_for_nearest_rounding];
    grid_parameters.cell_size *= 2.0;

    const auto tile_size = s64 { 1 } << tile_size_exponent;
    const auto world_size = s64 { 1 } << world_size_exponent;
    const auto tiles_origin = -world_size / 2;
    return LevelGrid { grid_parameters, { tiles_origin, tiles_origin }, exact_cast<u16>(tile_size) };
}

} // namespace ka
