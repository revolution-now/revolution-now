/****************************************************************
**create-natives.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-22.
*
* Description: Creates tribes and their dwellings and units.
*
*****************************************************************/
#pragma once

// ss
#include "ss/dwelling.rds.hpp"
#include "ss/native-enums.rds.hpp"

// gfx
#include "gfx/cartesian.hpp"

// refl
#include "refl/enum-map.hpp"

namespace rn {

/****************************************************************
** Fwd. Decls.
*****************************************************************/
struct IRand;
struct MapMatrix;
struct NativesState;
struct NativesSetup;
struct SS;

/****************************************************************
** Public API.
*****************************************************************/
DwellingId add_dwelling( MapMatrix& m, NativesState& natives,
                         IRand& rand, e_tribe tribe_type,
                         bool is_capital, gfx::point location );

refl::enum_map<e_tribe, base::maybe<gfx::point>> place_capitals(
    NativesSetup const& setup, MapMatrix const& m, IRand& rand );

[[nodiscard]] bool is_suitable_capital_tile( MapMatrix const& m,
                                             gfx::point p );

void grow_tribes( MapMatrix& m, NativesState& natives_state,
                  IRand& rand );

void create_initial_braves( SS& ss );

} // namespace rn
