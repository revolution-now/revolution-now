/****************************************************************
**bonuses.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-20.
*
* Description: OG resource distribution algorithm.
*
*****************************************************************/
#pragma once

// gfx
#include "gfx/cartesian.hpp"

// C++ standard library
#include <vector>

namespace rng {
struct HashedCellConfig;
}

namespace rn {

/****************************************************************
** Public API.
*****************************************************************/
struct BonusDistributor {
  // NOTE: the OG uses the same seed for the placement of all
  // three bonuses, thus the same object should be used to do all
  // three.
  BonusDistributor( gfx::size sz, int seed );

  using Distribution = std::vector<gfx::point>;

  Distribution lcr() const;
  Distribution prime_forest() const;
  Distribution prime_ground() const;

 private:
  Distribution distribute(
      rng::HashedCellConfig const& conf ) const;

  gfx::size const sz_;
  int const seed_;
};

} // namespace rn
