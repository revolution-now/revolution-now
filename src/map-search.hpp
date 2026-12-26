/****************************************************************
**map-search.hpp
*
* Project: Revolution Now
*
* Created by dsicilia on 2022-10-20.
*
* Description: Algorithms for searching the map.
*
*****************************************************************/
#pragma once

// rds
#include "map-search.rds.hpp"

// Revolution Now
#include "maybe.hpp"

// ss
#include "ss/colony-id.hpp"
#include "ss/nation.rds.hpp"

// gfx
#include "gfx/cartesian.hpp"

// base
#include "base/function-ref.hpp"

// C++ standard library
#include <vector>

namespace rn {

struct Colony;
struct NativesState;
struct SSConst;

enum class e_tribe;

// Returns a list of existing map squares spiraling outward from
// the starting point and which are within `max_distance`
// pythagorean distance from the start.
std::vector<gfx::point> outward_spiral_pythdist_search_existing(
    SSConst const& ss, gfx::point const start,
    double max_distance );

// This should only be called by code that does not need to ac-
// count for the visibility of a player.
maybe<FoundDwelling> find_nearest_dwelling_all_visibility(
    NativesState const& natives, gfx::point from );

// Find the closest colony within a pythagorean distance of
// `max_distance` that satisfies the predicate. Note that this
// function itself does not check visibility or ownership of the
// colonies in any way; if needed, that should be done in the
// predicate.
maybe<Colony const&> find_any_close_colony(
    SSConst const& ss, gfx::point location, double max_distance,
    base::function_ref<bool( Colony const& )> pred );

// Starting from (and including) `location`, find the square con-
// taining any colony that is either friendly or which has been
// found through exploration (that is, it is currently either
// visible or fogged) that is the shortest pythagorean distance
// away, among those whose distance is less than `max_distance`.
maybe<Colony const&> find_close_explored_colony(
    SSConst const& ss, e_player player, gfx::point location,
    double max_distance );

// Returns a list of friendly colonies spiraling outward from the
// starting point that are within a radius of `max_distance` to
// the start.
std::vector<ColonyId> close_friendly_colonies(
    SSConst const& ss, e_player player, gfx::point const start,
    double max_distance );

// Find the closest dwelling within the given pythagorean dis-
// tance (either explored or not) of a tribe that has been en-
// countered, and return its tribe.
maybe<e_tribe> find_close_encountered_tribe(
    SSConst const& ss, e_player player, gfx::point location,
    double max_distance );

} // namespace rn
