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

  point const cell = tile / conf.cell_size;
  point const p1   = tile % conf.cell_size;
  point const p2   = point{ .x = p1.x + 2, .y = p1.y + 2 } % 4;

  int const hash =
      ( seed + conf.shift + cell.dotted( conf.weights ) ) %
      conf.cycle;

  // Rastorized index of tile inside cell.
  int const rastor1 = p1.rastorized_vertical( conf.cell_size );
  int const rastor2 = p2.rastorized_vertical( conf.cell_size );

  return rastor1 == hash || ( conf.extra && rastor2 == hash );
}

} // namespace rng
