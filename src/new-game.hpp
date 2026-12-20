/****************************************************************
**new-game.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-16.
*
* Description: Helpers for constructing the non-map game state
*              when creating a new game.
*
*****************************************************************/
#pragma once

// ss
#include "ss/nation.rds.hpp"

// gfx
#include "gfx/cartesian.hpp"

// refl
#include "refl/enum-map.hpp"

namespace rn {

/****************************************************************
** Fwd. Decls.
*****************************************************************/
struct GameSettingsSetup;
struct IRand;
struct LandViewState;
struct MapMatrix;
struct NationsSetup;
struct OldWorldState;
struct Player;
struct PlayersState;
struct SettingsState;
struct SS;
struct StartingUnits;

enum class e_difficulty;

/****************************************************************
** Public API.
*****************************************************************/
// Given the map height and the number of enabled nations this
// will yield the list of possible starting rows, or nothing if
// there isn't enough space.
base::maybe<std::vector<int>> compute_starting_rows(
    int map_h, int num_enabled_nations );

base::maybe<refl::enum_map<e_nation, int>> assign_starting_rows(
    NationsSetup const& setup, bool is_loaded_map,
    std::vector<int> const& rows, IRand& rand );

base::maybe<int> compute_starting_column( MapMatrix const& m,
                                          int row );

void create_settings_state( GameSettingsSetup const& setup,
                            SettingsState& settings );

// Returns the starting point for the nation's ship.
base::expect<gfx::point> create_starting_units(
    SS& ss, Player& player, e_nation nation,
    StartingUnits const& starting_units, MapMatrix const& m,
    int row );

void create_landview_state(
    NationsSetup const& nations,
    refl::enum_map<e_nation, gfx::point> const& starting_points,
    LandViewState& land_view_state );

void create_revolution_state( e_difficulty difficulty,
                              Player& player );

void create_old_world_state( SettingsState const& settings,
                             IRand& rand, Player& player,
                             OldWorldState& old_world );

void init_market_prices( PlayersState& players, IRand& rand );

} // namespace rn
