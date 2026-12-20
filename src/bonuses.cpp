/****************************************************************
**bonuses.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-20.
*
* Description: OG Resource distribution algorithm.
*
*****************************************************************/
#include "bonuses.hpp"

// gfx
#include "gfx/cartesian.hpp"
#include "gfx/iter.hpp"

// base
#include "base/maybe.hpp"

namespace rn {

namespace {

using namespace std;

using ::base::maybe;
using ::gfx::point;
using ::gfx::rect;
using ::gfx::rect_iterator;
using ::gfx::size;

/****************************************************************
** PlacementConfig
*****************************************************************/
struct PlacementConfig {
  // Placement seed.  Only matters mod 32 in the OG.
  int seed = {};

  // Size of a cell side in tiles (OG=4).
  int cell = {};

  // The hash is modded by this quantity to select the tile in-
  // side the cell. The OG puts this value at 32 for LCRs which
  // means that half the resulting values will not be in the
  // [0,16) range required for a placement in the 4x4 cell, and
  // thus that cell will not have an LCR. This is why LCRs are
  // less dense then ground/forest resources which use a value of
  // 16, thus placing in every cell.
  int cycle = {};

  // Shift result horizontally by this number of cells. The OG
  // uses this to shift ground resources four tiles (one cell) to
  // the right of forest resources.
  int shift = {};

  // When true, we place two per cell instead of one.
  bool extra = {};
};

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
[[nodiscard]] bool hashed_cell_placement(
    PlacementConfig const& conf, point const tile ) {
  int const x          = tile.x + 1;
  int const y          = tile.y + 1;
  int const cell       = conf.cell;
  int const cell_x     = x / cell;
  int const cell_y     = y / cell;
  int const cell_idx_x = x % cell;
  int const cell_idx_y = y % cell;

  int const hash = [&] {
    int res = conf.seed + cell_x * 17 + cell_y * 19 + conf.shift;
    // This needs to be non-negative because our modulo won't re-
    // ally work right if it is negative, and in the OG it is not
    // supposed to be negative.
    CHECK_GE( res, 0 );
    res = res % conf.cycle;
    return res;
  }();

  int const tile_idx_1 = cell_idx_x * cell + cell_idx_y;
  maybe<int> tile_idx_2;
  if( conf.extra ) tile_idx_2 = tile_idx_1 ^ 10;

  return tile_idx_1 == hash or tile_idx_2 == hash;
}

vector<point> distribute( size const sz,
                          PlacementConfig const& conf ) {
  vector<point> res;
  res.reserve( sz.area() );
  rect const r{ .origin = {}, .size = sz };
  for( point const tile : rect_iterator( r ) )
    if( hashed_cell_placement( conf, tile ) )
      res.push_back( tile );
  return res;
}

vector<point> compute_prime_resources( size const sz,
                                       int const seed,
                                       int const shift ) {
  return distribute( sz, { .seed  = seed,
                           .cell  = 4,
                           .cycle = 16,
                           .shift = shift,
                           .extra = true } );
}

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
vector<point> compute_lost_city_rumors( size const sz,
                                        int const seed ) {
  return distribute( sz, { .seed  = seed,
                           .cell  = 4,
                           .cycle = 32,
                           .shift = 8,
                           .extra = false } );
}

vector<point> compute_prime_forest_resources( size const sz,
                                              int const seed ) {
  // The OG shifts the ground and forest resources relative to
  // each other so that they don't overlap. A shift of -1 here is
  // a shift to the right of 1 cell (4 tiles).
  int const shift = -1;
  return compute_prime_resources( sz, seed, shift );
}

vector<point> compute_prime_ground_resources( size const sz,
                                              int const seed ) {
  int const shift = 0;
  return compute_prime_resources( sz, seed, shift );
}

} // namespace rn
