/****************************************************************
**society.hpp
*
* Project: Revolution Now
*
* Created by dsicilia on 2022-11-04.
*
* Description: Abstraction for nations and tribes.
*
*****************************************************************/
#pragma once

#include "core-config.hpp"

// Revolution Now
#include "maybe.hpp"

// Rds
#include "society.rds.hpp"

// gfx
#include "gfx/cartesian.hpp"
#include "gfx/pixel.hpp"

namespace rn {

struct IVisibility;
struct SSConst;

// Checks the map square in question to see if there are any
// units, colonies, or indian dwellings there. If so then it re-
// turns the society to which they belong. Note that, if there is
// a result, there is a unique result, since a single square can
// never be occupied by entities from different societies, even
// ones that are at peace. Note that when a missionary is working
// in a native dwelling the missionary is technically not owned
// by the map, so in that case this will always return the tribe
// of the native dwelling.
//
// NOTE: this is only to be used on squares that are clear to the
// current viewer since it does not take into account visibility.
maybe<Society> society_on_real_square( SSConst const& ss,
                                       gfx::point tile );

// As seen from a given visibility. This one should be preferred
// unless there is a reason that full visibility always needs to
// be used.
VisibleSociety society_on_visible_square( SSConst const& ss,
                                          IVisibility const& viz,
                                          gfx::point tile );

// Gets the color associated with the society. E.g. this is the
// one that will be used to paint the flag color of a unit and
// the banner of a colony or native dwelling.
gfx::pixel flag_color_for_society( Society const& society );

} // namespace rn
