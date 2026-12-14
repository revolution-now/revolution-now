/****************************************************************
**game-setup.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2025-12-20.
*
* Description: Creates UI sequences used to game-setup the game.
*
*****************************************************************/
#pragma once

// rds
#include "game-setup.rds.hpp"

// Revolution Now
#include "game-setup.rds.hpp"
#include "maybe.hpp"
#include "wait.hpp"

namespace rn {

/****************************************************************
** Fwd. Decls.
*****************************************************************/
struct ExchangeKeyGenerationMethod;
struct IGui;
struct IRand;
struct IEngine;
struct Planes;

/****************************************************************
** Public API.
*****************************************************************/
ExchangeKey create_classic_game_key(
    IRand& rand, ClassicGameSetupParamsEvaluated const& params );

ExchangeKey create_default_game_key(
    IRand& rand, ClassicGameSetupParamsCommon const& common );

ExchangeKey create_classic_customized_game_key(
    IRand& rand, ClassicGameSetupParams const& params );

ExchangeKey create_america_game_key(
    IRand& rand, ClassicGameSetupParamsCommon const& common );

wait<maybe<ClassicGameSetupParamsCommon>>
create_classic_game_common_params( IEngine& engine,
                                   Planes& planes, IGui& gui );

wait<maybe<ClassicGameSetupParamsCustom>>
create_classic_game_custom_params( IEngine& engine,
                                   Planes& planes, IGui& gui );

wait<maybe<ExchangeKey>> create_customized_game_key(
    IEngine& engine, Planes& planes, IGui& gui,
    e_customization_mode mode,
    ExchangeKeyGenerationMethod& method );

base::valid_or<std::string> validate_game_key(
    ExchangeKey const& setup );

// Reseed all seeds in the structure, but keep all other parame-
// ters the same.
void randomize_game_key_seeds( IRand& rand, ExchangeKey& setup );

// Exposed for testing.
[[nodiscard]] int compute_corridor_rows( int map_h );

} // namespace rn
