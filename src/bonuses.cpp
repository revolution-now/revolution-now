/****************************************************************
**bonuses.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-20.
*
* Description: OG resource distribution algorithm.
*
*****************************************************************/
#include "bonuses.hpp"

// rand
#include "rand/hashed-cell.hpp"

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
using ::rng::HashedCellConfig;

vector<point> distribute( size const sz, int const seed,
                          HashedCellConfig const& conf ) {
  vector<point> res;
  res.reserve( sz.area() );
  rect const r{ .origin = {}, .size = sz };
  for( point const tile : rect_iterator( r ) )
    if( hashed_cell_placement( conf, tile, seed ) )
      res.push_back( tile );
  return res;
}

vector<point> compute_prime_resources( size const sz,
                                       int const seed,
                                       int const shift ) {
  return distribute( sz, seed,
                     { .cell_size = 4,
                       .cycle     = 16,
                       .shift     = shift,
                       .extra     = true } );
}

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
vector<point> compute_lost_city_rumors( size const sz,
                                        int const seed ) {
  return distribute( sz, seed,
                     { .cell_size = 4,
                       .cycle     = 32,
                       .shift     = 8,
                       .extra     = false } );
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
