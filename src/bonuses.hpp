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

namespace rn {

/****************************************************************
** Public API.
*****************************************************************/
std::vector<gfx::point> compute_lost_city_rumors( gfx::size sz,
                                                  int seed );

std::vector<gfx::point> compute_prime_forest_resources(
    gfx::size sz, int seed );

std::vector<gfx::point> compute_prime_ground_resources(
    gfx::size sz, int seed );

} // namespace rn
