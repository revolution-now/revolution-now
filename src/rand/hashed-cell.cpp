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
using ::gfx::point;

} // namespace

/****************************************************************
** OG Hashed Cell Placement.
*****************************************************************/
bool hashed_cell_placement( HashedCellConfig const& conf,
                            point tile, int const seed ) {
  tile += { .w = 1, .h = 1 }; // OG coords.

  point const cell  = tile / conf.cell_size;
  point const inner = tile % conf.cell_size;

  int const hash =
      ( seed + conf.shift + cell.dotted( conf.weights ) ) %
      conf.cycle;

  // Rastorized index of tile inside cell.
  auto const tile1 = inner.rastorized_vertical( conf.cell_size );
  auto const tile2 = conf.extra ? tile1 ^ 0b1010 : maybe<int>();

  return tile1 == hash || tile2 == hash;
}

} // namespace rng
