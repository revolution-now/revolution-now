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
struct TribeSetup;

/****************************************************************
** Public API.
*****************************************************************/
Dwelling create_dwelling( e_tribe tribe_type, bool is_capital );

void add_dwelling( MapMatrix& m, NativesState& natives,
                   e_tribe tribe_type, gfx::point location,
                   Dwelling&& dwelling );

refl::enum_map<e_tribe, base::maybe<gfx::point>> place_capitals(
    NativesSetup const& setup, MapMatrix const& m, IRand& rand );

[[nodiscard]] bool is_suitable_capital_tile( MapMatrix const& m,
                                             gfx::point p );

void grow_tribes( MapMatrix& m, NativesState& natives_state,
                  IRand& rand );

} // namespace rn
