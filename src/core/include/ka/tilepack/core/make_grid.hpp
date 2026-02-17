#pragma once

#include <optional>

#include <ka/tilepack/core/grid.hpp>

namespace ka
{

/// @brief Constructs a `LevelGrid` object for a given tile level.
/// @param tile_z Tile level.
/// @param coarse_bits Number of bits for geometry coordinate coarsing.
/// @returns A `std::optional` containing the constructed grid, or an empty optional if such grid is not possible.
[[nodiscard]] std::optional<LevelGrid> make_grid(int tile_z, int coarse_bits) noexcept;

} // namespace ka
