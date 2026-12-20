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

// config
#include "config/map-gen.rds.hpp"

// rand
#include "rand/hashed-cell.hpp"

// gfx
#include "gfx/cartesian.hpp"
#include "gfx/iter.hpp"

namespace rn {

namespace {

using namespace std;

using ::gfx::point;
using ::gfx::rect;
using ::gfx::rect_iterator;
using ::gfx::size;
using ::rng::HashedCellConfig;

auto const& conf() {
  return config_map_gen.bonuses.distribution;
}

} // namespace

/****************************************************************
** BonusDistributor
*****************************************************************/
BonusDistributor::BonusDistributor( size const sz,
                                    int const seed )
  : sz_( sz ), seed_( seed ) {}

vector<point> BonusDistributor::distribute(
    HashedCellConfig const& conf ) const {
  vector<point> res;
  if( seed_ == 0 )
    // The OG disables bonus placement when the seed is zero, so
    // we should replicate that. But note that when a game is
    // generated we never actually choose zero as a value (nor
    // does the OG), so this is just relevant when manually cre-
    // ating a game key.
    return res;
  res.reserve( sz_.area() );
  rect const r{ .origin = {}, .size = sz_ };
  for( point const tile : rect_iterator( r ) )
    if( hashed_cell_placement( conf, tile, seed_ ) )
      res.push_back( tile );
  return res;
}

vector<point> BonusDistributor::lcr() const {
  return distribute( conf().lost_city_rumors );
}

vector<point> BonusDistributor::prime_forest() const {
  return distribute( conf().prime_forest_resources );
}

vector<point> BonusDistributor::prime_ground() const {
  return distribute( conf().prime_ground_resources );
}

} // namespace rn
