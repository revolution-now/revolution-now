/****************************************************************
**map-gen.hpp
*
* Project: Revolution Now
*
* Created by dsicilia on 2022-04-21.
*
* Description: Map-generator related helpers.
*
*****************************************************************/
#pragma once

// gfx
#include "gfx/cartesian.hpp"

namespace rn {

/****************************************************************
** Fwd. Decls.
*****************************************************************/
struct BonusesSetup;
struct CorridorClearingSetup;
struct IMapUpdater;
struct IRand;
struct MapMatrix;
struct TerrainState;
struct WeatherValue;

/****************************************************************
** Public API.
*****************************************************************/
void remove_islands( MapMatrix& m );

void remove_crosses( MapMatrix& m );

[[nodiscard]] gfx::rect compute_land_zone( gfx::size world_sz );

void reset_terrain( IMapUpdater& map_updater, gfx::size sz );

// Returns realized density.
double place_arctic( MapMatrix& m, IRand& rand, double density );

void generate_proto_tiles( TerrainState& root );

void add_lakes( MapMatrix& m, IRand& rand, int target );

void create_ocean_corridor( CorridorClearingSetup const& setup,
                            bool arctic_enabled, MapMatrix& m );

void place_sea_lane( MapMatrix& m );

void place_pacific_ocean( MapMatrix& m );

void enforce_left_right_sea_lane( MapMatrix& m );

// This is basically a deterministic function from entropy to OG
// placement seed, which is a two byte signed int in the range
// [1,0x7fff]. Note however that its value only actually matters
// mod 32, but we keep the two bytes anyway. NOTE: if bonuses are
// disabled then the placement seed returned is zero, which the
// OG recognizes as meaning "suppress all bonuses".
int16_t derive_placement_seed( BonusesSetup const& seed );

// Note that if bonuses are disabled then the seed will be zero,
// and no bonuses will be placed (mirrors OG behavior).
void place_bonuses( MapMatrix& m, int seed );

} // namespace rn
