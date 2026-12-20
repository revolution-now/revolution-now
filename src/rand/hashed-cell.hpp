/****************************************************************
**hashed-cell.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-20.
*
* Description: OG resource distribution algorithm.
*
*****************************************************************/
#pragma once

// rds
#include "hashed-cell.rds.hpp"

// gfx
#include "gfx/cartesian.hpp"

namespace rng {

// This function, together with the appropriate config numbers,
// represents the object distribution algorithm used by the orig-
// inal game to distribute land resources, forest resources, and
// lost city rumors. It matches the output of the original game's
// algorithm precisely. This algorithm was actually inherited by
// the OG from the Civilization 1 game which also used it to
// place its goody huts and resources. It was likely chosen to
// provide even a sufficiently random but even distribution in a
// way that can be computed very efficiently given a map square.
// The latter is important because the original game does not
// store or precompute the locations of these resources; it needs
// to recompute them on each query of a tile.
//
// The way it works is that the map is divided into 4x4 cells
// containing 16 tiles each. Then for each cell, a hash is com-
// puted based on the cell's location. The value of that hash is
// then used to determine where to place the object(s) in that
// cell. This is a nice algo because it is very fast (good for
// the OG, not so important for us because we precompute these
// and store them in the map), and it ensures random placement
// but still with sufficient order and consistency over the map
// (i.e., without clustering that would happen if the placement
// was fully random).
//
// It could be argued that something like Poisson disk sampling
// might be a better alternative here for a modern game without
// the resource constraints of the OG. But we want to keep the OG
// algo so that we can retain interoperability with OG sav files.
[[nodiscard]] bool hashed_cell_placement(
    HashedCellConfig const& conf, gfx::point const tile,
    int const seed );

} // namespace rng
