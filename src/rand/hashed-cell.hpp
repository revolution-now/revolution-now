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

[[nodiscard]] bool hashed_cell_placement(
    HashedCellConfig const& conf, gfx::point const tile,
    int const seed );

} // namespace rng
