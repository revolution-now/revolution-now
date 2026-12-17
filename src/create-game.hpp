/****************************************************************
**create-game.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2025-12-20.
*
* Description: Handles the setup of a new game.
*
*****************************************************************/
#pragma once

// Revolution Now
#include "game-setup.rds.hpp"

// base
#include "base/valid.hpp"

namespace rn {

/****************************************************************
** Fwd. Decls.
*****************************************************************/
struct ExchangeKeyGenerationMethod;
struct IMapUpdater;
struct IRand;
struct SS;

/****************************************************************
** Public API.
*****************************************************************/
base::valid_or<std::string> create_game_from_exchange_key(
    SS& ss, IMapUpdater& map_updater, IRand& rand,
    lua::state& lua, ExchangeKey const& setup,
    ExchangeKeyGenerationMethod const& key_creation_method );

} // namespace rn
