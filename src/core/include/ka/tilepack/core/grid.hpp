#pragma once

#include <ka/exact/GridRounding.hpp>
#include <ka/tilecut/TileCellGrid.hpp>

namespace ka
{

/// @brief Defines the tile size, the grid cell size, and the rounding direction for coordinates.
using LevelGrid = TileCellGrid<GridRounding::NearestNode>;

} // namespace ka
