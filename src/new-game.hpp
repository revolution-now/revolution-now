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
struct MapMatrix;
struct NationsSetup;
struct SettingsState;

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

} // namespace rn
