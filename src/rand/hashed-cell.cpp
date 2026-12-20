/****************************************************************
**hashed-cell.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-20.
*
* Description: OG resource distribution algorithm.
*
*****************************************************************/
#include "hashed-cell.hpp"

namespace rng {

namespace {

using namespace std;

using ::base::maybe;
using ::base::nothing;
using ::gfx::point;

} // namespace

/****************************************************************
** OG Hashed Cell Placement.
*****************************************************************/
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
bool hashed_cell_placement( HashedCellConfig const& conf,
                            point const tile, int const seed ) {
  int const x          = tile.x + 1;
  int const y          = tile.y + 1;
  int const cell_size  = conf.cell_size;
  int const cell_x     = x / cell_size;
  int const cell_y     = y / cell_size;
  int const cell_idx_x = x % cell_size;
  int const cell_idx_y = y % cell_size;

  int const hash = [&] {
    int res = seed + cell_x * 17 + cell_y * 19 + conf.shift;
    // This needs to be non-negative because our modulo won't re-
    // ally work right if it is negative, and in the OG it is not
    // supposed to be negative.
    CHECK_GE( res, 0 );
    res = res % conf.cycle;
    return res;
  }();

  int const tile_idx_1 = cell_idx_x * cell_size + cell_idx_y;
  maybe<int> const tile_idx_2 =
      conf.extra ? tile_idx_1 ^ 10 : maybe<int>();

  return tile_idx_1 == hash or tile_idx_2 == hash;
}

} // namespace rng
