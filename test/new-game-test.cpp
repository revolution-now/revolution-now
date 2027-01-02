/****************************************************************
**new-game-test.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-16.
*
* Description: Unit tests for the new-game module.
*
*****************************************************************/
#include "test/testing.hpp"

// Under test.
#include "src/new-game.hpp"

// Testing.
#include "test/fake/world.hpp"
#include "test/mocking.hpp"
#include "test/mocks/irand.hpp"

// Revolution Now
#include "src/harbor-units.hpp"

// ss
#include "src/ss/key.rds.hpp"
#include "src/ss/land-view.rds.hpp"
#include "src/ss/map-matrix.hpp"
#include "src/ss/old-world-state.rds.hpp"
#include "src/ss/options.rds.hpp"
#include "src/ss/player.rds.hpp"
#include "src/ss/players.rds.hpp"
#include "src/ss/settings.rds.hpp"
#include "src/ss/units.hpp"

// refl
#include "src/refl/to-str.hpp"

// base
#include "src/base/to-str-ext-std.hpp"

// C++ standard library
#include <algorithm>

// Must be last.
#include "test/catch-common.hpp" // IWYU pragma: keep

namespace rn {
namespace {

using namespace std;

using ::base::maybe;
using ::base::nothing;
using ::refl::enum_map;

/****************************************************************
** Fake World Setup
*****************************************************************/
struct world : testing::World {
  world() {
    using enum e_player;
    add_player( english );
    set_default_player_type( english );
    set_default_player_as_human();
    create_default_map();
  }

  void create_default_map() {
    static MapSquare const S = make_ocean();
    static MapSquare const _ = make_grassland();
    // clang-format off
    vector<MapSquare> tiles{/*
          0 1 2 3 4 5 6 7
      0*/ S,_,_,_,_,_,_,S, /*0
      1*/ S,_,_,_,_,_,_,S, /*1
      2*/ S,_,_,_,_,_,_,S, /*2
      3*/ S,_,_,_,_,_,_,S, /*3
      4*/ S,_,_,_,_,_,_,S, /*4
      5*/ S,_,_,_,_,_,_,S, /*5
      6*/ S,_,_,_,_,_,_,S, /*6
      7*/ S,_,_,_,_,_,_,S, /*7
          0 1 2 3 4 5 6 7
    */};
    // clang-format on
    build_map( std::move( tiles ), 8 );
  }
};

/****************************************************************
** Test Cases
*****************************************************************/
TEST_CASE( "[new-game] compute_starting_rows" ) {
  int map_h     = {};
  int n_enabled = {};
  vector<int> expected;

  auto const f = [&] [[clang::noinline]] {
    return compute_starting_rows( map_h, n_enabled );
  };

  REQUIRE( compute_starting_rows( 5, -1 ) == nothing );
  // The middle of an odd-height map should be exact even when
  // the individual gaps are fractional.
  auto const many = compute_starting_rows( 243, 13 );
  REQUIRE( many.has_value() );
  REQUIRE( many->size() == 13 );
  REQUIRE( ( *many )[6] == 121 );

  map_h     = 0;
  n_enabled = 0;
  expected  = {};
  REQUIRE( f() == expected );

  map_h     = 1;
  n_enabled = 0;
  expected  = {};
  REQUIRE( f() == expected );

  map_h     = 4;
  n_enabled = 0;
  expected  = {};
  REQUIRE( f() == expected );

  map_h     = 8;
  n_enabled = 0;
  expected  = {};
  REQUIRE( f() == expected );

  map_h     = 9;
  n_enabled = 0;
  expected  = {};
  REQUIRE( f() == expected );

  map_h     = 10;
  n_enabled = 0;
  expected  = {};
  REQUIRE( f() == expected );

  map_h     = 25;
  n_enabled = 0;
  expected  = {};
  REQUIRE( f() == expected );

  map_h     = 70;
  n_enabled = 0;
  expected  = {};
  REQUIRE( f() == expected );

  map_h     = 0;
  n_enabled = 1;
  REQUIRE( f() == nothing );

  map_h     = 1;
  n_enabled = 1;
  expected  = { 0 };
  REQUIRE( f() == expected );

  map_h     = 4;
  n_enabled = 1;
  expected  = { 1 };
  REQUIRE( f() == expected );

  map_h     = 8;
  n_enabled = 1;
  expected  = { 3 };
  REQUIRE( f() == expected );

  map_h     = 9;
  n_enabled = 1;
  expected  = { 4 };
  REQUIRE( f() == expected );

  map_h     = 10;
  n_enabled = 1;
  expected  = { 4 };
  REQUIRE( f() == expected );

  map_h     = 25;
  n_enabled = 1;
  expected  = { 12 };
  REQUIRE( f() == expected );

  map_h     = 70;
  n_enabled = 1;
  expected  = { 34 };
  REQUIRE( f() == expected );

  map_h     = 0;
  n_enabled = 2;
  REQUIRE( f() == nothing );

  map_h     = 1;
  n_enabled = 2;
  REQUIRE( f() == nothing );

  map_h     = 4;
  n_enabled = 2;
  expected  = { 0, 2 };
  REQUIRE( f() == expected );

  map_h     = 8;
  n_enabled = 2;
  expected  = { 2, 5 };
  REQUIRE( f() == expected );

  map_h     = 9;
  n_enabled = 2;
  expected  = { 2, 5 };
  REQUIRE( f() == expected );

  map_h     = 10;
  n_enabled = 2;
  expected  = { 2, 6 };
  REQUIRE( f() == expected );

  map_h     = 25;
  n_enabled = 2;
  expected  = { 7, 16 };
  REQUIRE( f() == expected );

  map_h     = 70;
  n_enabled = 2;
  expected  = { 22, 46 };
  REQUIRE( f() == expected );

  map_h     = 0;
  n_enabled = 3;
  REQUIRE( f() == nothing );

  map_h     = 1;
  n_enabled = 3;
  REQUIRE( f() == nothing );

  map_h     = 4;
  n_enabled = 3;
  expected  = { 0, 1, 2 };
  REQUIRE( f() == expected );

  map_h     = 8;
  n_enabled = 3;
  expected  = { 1, 3, 5 };
  REQUIRE( f() == expected );

  map_h     = 9;
  n_enabled = 3;
  expected  = { 1, 4, 6 };
  REQUIRE( f() == expected );

  map_h     = 10;
  n_enabled = 3;
  expected  = { 1, 4, 7 };
  REQUIRE( f() == expected );

  map_h     = 25;
  n_enabled = 3;
  expected  = { 5, 12, 18 };
  REQUIRE( f() == expected );

  map_h     = 70;
  n_enabled = 3;
  expected  = { 16, 34, 52 };
  REQUIRE( f() == expected );

  map_h     = 0;
  n_enabled = 4;
  REQUIRE( f() == nothing );

  map_h     = 1;
  n_enabled = 4;
  REQUIRE( f() == nothing );

  map_h     = 4;
  n_enabled = 4;
  expected  = { 0, 1, 2, 3 };
  REQUIRE( f() == expected );

  map_h     = 8;
  n_enabled = 4;
  expected  = { 0, 2, 4, 6 };
  REQUIRE( f() == expected );

  map_h     = 9;
  n_enabled = 4;
  expected  = { 1, 3, 5, 7 };
  REQUIRE( f() == expected );

  map_h     = 10;
  n_enabled = 4;
  expected  = { 1, 3, 5, 7 };
  REQUIRE( f() == expected );

  map_h     = 25;
  n_enabled = 4;
  expected  = { 4, 9, 14, 19 };
  REQUIRE( f() == expected );

  map_h     = 70;
  n_enabled = 4;
  expected  = { 13, 27, 41, 55 };
  REQUIRE( f() == expected );

  map_h     = 0;
  n_enabled = 8;
  REQUIRE( f() == nothing );

  map_h     = 1;
  n_enabled = 8;
  REQUIRE( f() == nothing );

  map_h     = 4;
  n_enabled = 8;
  REQUIRE( f() == nothing );

  map_h     = 8;
  n_enabled = 8;
  expected  = { 0, 1, 2, 3, 4, 5, 6, 7 };
  REQUIRE( f() == expected );

  map_h     = 9;
  n_enabled = 8;
  expected  = { 0, 1, 2, 3, 4, 5, 6, 7 };
  REQUIRE( f() == expected );

  map_h     = 10;
  n_enabled = 8;
  expected  = { 0, 1, 2, 3, 5, 6, 7, 8 };
  REQUIRE( f() == expected );

  map_h     = 25;
  n_enabled = 8;
  expected  = { 1, 4, 7, 10, 13, 16, 19, 22 };
  REQUIRE( f() == expected );

  map_h     = 70;
  n_enabled = 8;
  expected  = { 6, 14, 22, 30, 38, 46, 54, 62 };
  REQUIRE( f() == expected );
}

TEST_CASE( "[new-game] assign_starting_rows" ) {
  MockIRand rand;
  NationsSetup setup;
  bool is_loaded_map = {};
  vector<int> rows;
  enum_map<e_nation, int> expected;

  auto const f = [&] [[clang::noinline]] {
    return assign_starting_rows( setup, is_loaded_map, rows,
                                 rand );
  };

  using enum e_nation;
  using enum e_player_control;

  setup.nations = {};
  rows          = {};

  expected = {};
  expect_shuffle( rand, {} );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = human,
      },
    },
  };
  rows = { 34 };

  expected = {
    { spanish, 34 },
  };
  expect_shuffle( rand, { 0 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = ai,
      },
    },
  };
  rows = { 34 };

  expected = {
    { spanish, 34 },
  };
  expect_shuffle( rand, { 0 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = human,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = human,
      },
    },
  };
  rows = { 22, 46 };

  expected = {
    { spanish, 22 },
    { dutch, 46 },
  };
  expect_shuffle( rand, { 1, 0 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = ai,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = human,
      },
    },
  };
  rows = { 22, 46 };

  expected = {
    { spanish, 46 },
    { dutch, 22 },
  };
  expect_shuffle( rand, { 1, 0 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = ai,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = ai,
      },
    },
  };
  rows = { 22, 46 };

  expected = {
    { spanish, 22 },
    { dutch, 46 },
  };
  expect_shuffle( rand, { 1, 0 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      french,
      NationSetup{
        .name    = "leader_2",
        .control = human,
      },
    },
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = ai,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = ai,
      },
    },
  };
  rows = { 16, 34, 52 };

  // Shuffled rows: { 34, 52, 16 }
  expected = {
    { french, 16 },
    { spanish, 52 },
    { dutch, 34 },
  };
  expect_shuffle( rand, { 1, 2, 0 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      english,
      NationSetup{
        .name    = "leader_1",
        .control = ai,
      },
    },
    {
      french,
      NationSetup{
        .name    = "leader_2",
        .control = ai,
      },
    },
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = ai,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = ai,
      },
    },
  };
  rows = { 13, 27, 41, 55 };

  expected = {
    { english, 55 },
    { french, 41 },
    { spanish, 27 },
    { dutch, 13 },
  };
  expect_shuffle( rand, { 0, 1, 2, 3 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      english,
      NationSetup{
        .name    = "leader_1",
        .control = ai,
      },
    },
    {
      french,
      NationSetup{
        .name    = "leader_2",
        .control = human,
      },
    },
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = ai,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = ai,
      },
    },
  };
  rows = { 13, 27, 41, 55 };

  // For each possible French start, every ordering of the
  // other three nations must be reachable. In particular the
  // other middle slot must not always go to England.
  for( int slot : { 1, 2 } ) {
    vector<int> remaining = rows;
    remaining.erase( remaining.begin() + slot );
    vector<int> order{ 0, 1, 2 };
    do {
      CAPTURE( slot, order );
      rand.EXPECT__uniform_int( 1, 2 ).returns( slot );
      expect_shuffle( rand, order );
      expected = {
        { english, remaining[order[2]] },
        { french, rows[slot] },
        { spanish, remaining[order[1]] },
        { dutch, remaining[order[0]] },
      };
      REQUIRE( f() == expected );
    } while( next_permutation( order.begin(), order.end() ) );
  }

  setup.nations = {
    {
      english,
      NationSetup{
        .name    = "leader_1",
        .control = ai,
      },
    },
    {
      french,
      NationSetup{
        .name    = "leader_2",
        .control = human,
      },
    },
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = human,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = ai,
      },
    },
  };
  rows = { 13, 27, 41, 55 };

  // Shuffled rows: { 13, 27, 41, 55 }
  expected = {
    { english, 27 },
    { french, 55 },
    { spanish, 41 },
    { dutch, 13 },
  };
  expect_shuffle( rand, { 0, 1, 2, 3 } );
  REQUIRE( f() == expected );

  // Shuffled rows: { 41, 27, 55, 13 }
  expected = {
    { english, 27 },
    { french, 13 },
    { spanish, 55 },
    { dutch, 41 },
  };
  expect_shuffle( rand, { 2, 1, 3, 0 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      english,
      NationSetup{
        .name    = "leader_1",
        .control = human,
      },
    },
    {
      french,
      NationSetup{
        .name    = "leader_2",
        .control = human,
      },
    },
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = human,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = human,
      },
    },
  };
  rows = { 13, 27, 41, 55 };

  // Shuffled rows: { 13, 27, 41, 55 }
  expected = {
    { english, 55 },
    { french, 41 },
    { spanish, 27 },
    { dutch, 13 },
  };
  expect_shuffle( rand, { 0, 1, 2, 3 } );
  REQUIRE( f() == expected );

  // Shuffled rows: { 41, 27, 55, 13 }
  expected = {
    { english, 13 },
    { french, 55 },
    { spanish, 27 },
    { dutch, 41 },
  };
  expect_shuffle( rand, { 2, 1, 3, 0 } );
  REQUIRE( f() == expected );

  setup.nations = {
    {
      english,
      NationSetup{
        .name    = "leader_1",
        .control = ai,
      },
    },
    {
      french,
      NationSetup{
        .name    = "leader_2",
        .control = human,
      },
    },
    {
      spanish,
      NationSetup{
        .name    = "leader_3",
        .control = ai,
      },
    },
    {
      dutch,
      NationSetup{
        .name    = "leader_4",
        .control = ai,
      },
    },
  };
  rows          = { 13, 27, 41, 55 };
  is_loaded_map = true;

  expected = {
    { english, 41 },
    { french, 55 },
    { spanish, 27 },
    { dutch, 13 },
  };
  expect_shuffle( rand, { 0, 1, 2, 3 } );
  REQUIRE( f() == expected );
  rows.pop_back();
  REQUIRE( f() == nothing );
  rows = { 1, 2, 3, 4, 5 };
  REQUIRE( f() == nothing );
}

TEST_CASE( "[new-game] compute_starting_column" ) {
  world w;

  static MapSquare const _ = w.make_ocean();
  static MapSquare const S = w.make_sea_lane();
  static MapSquare const o = w.make_grassland();

  // NOTE: each of the rows in the map below are important for
  // testing an edge case.

  // clang-format off
  vector<MapSquare> tiles{/*
        0 1 2 3 4 5 6 7
    0*/ S,S,S,S,S,S,S,S, /*0
    1*/ _,S,S,S,o,S,S,S, /*1
    2*/ S,_,o,S,S,_,S,S, /*2
    3*/ S,_,S,S,_,_,o,S, /*3
    4*/ _,_,_,_,_,_,_,_, /*4
    5*/ S,_,_,o,_,_,_,_, /*5
    6*/ S,_,_,o,_,S,S,S, /*6
    7*/ S,_,_,_,_,o,S,S, /*7
    8*/ S,o,o,_,_,_,S,S, /*8
    9*/ _,S,S,S,S,S,S,S, /*9
    a*/ _,_,S,_,_,o,o,o, /*a
    b*/ _,S,o,S,S,_,_,_, /*b
    c*/ _,S,S,S,S,o,_,_, /*c
    d*/ _,_,S,S,S,S,_,_, /*d
    e*/ _,_,_,_,_,_,_,S, /*e
        0 1 2 3 4 5 6 7
  */};
  // clang-format on
  w.build_map( std::move( tiles ), 8 );

  auto const f = [&] [[clang::noinline]] ( int const row ) {
    return compute_starting_column( w.map_matrix(), row );
  };

  REQUIRE( f( 0 ) == 0 );
  REQUIRE( f( 1 ) == 5 );
  REQUIRE( f( 2 ) == 6 );
  REQUIRE( f( 3 ) == 7 );
  REQUIRE( f( 4 ) == nothing );
  REQUIRE( f( 5 ) == nothing );
  REQUIRE( f( 6 ) == 5 );
  REQUIRE( f( 7 ) == 6 );
  REQUIRE( f( 8 ) == 6 );
  REQUIRE( f( 9 ) == 1 );
  REQUIRE( f( 10 ) == nothing );
  REQUIRE( f( 11 ) == 3 );
  REQUIRE( f( 12 ) == nothing );
  REQUIRE( f( 13 ) == 2 );
  REQUIRE( f( 14 ) == 7 );
  REQUIRE( f( -1 ) == nothing );
  REQUIRE( f( 15 ) == nothing );

  w.build_map( { S, _, o }, 1 );
  REQUIRE( f( 0 ) == 0 );
  REQUIRE( f( 1 ) == nothing );
  REQUIRE( f( 2 ) == nothing );
}

TEST_CASE( "[new-game] create_settings_state" ) {
  GameSettingsSetup setup;
  SettingsState settings, expected;

  auto const f = [&] [[clang::noinline]] {
    create_settings_state( setup, settings );
  };

  using enum e_difficulty;
  using enum e_wagon_train_limit_mode;
  using enum e_game_menu_option;

  f();
  expected = SettingsState{
    .game_setup_options =
        { .difficulty       = discoverer,
          .customized_rules = { .enable_war_of_succession =
                                    false,
                                .ref_can_spawn_ships     = false,
                                .withdraw_on_declaration = false,
                                .deadline_for_winning = nothing,
                                .wagon_train_limit_mode =
                                    classic } },
    .in_game_options =
        { .game_menu_options = { { show_indian_moves, true },
                                 { show_foreign_moves, true },
                                 { fast_piece_slide, false },
                                 { end_of_turn, false },
                                 { autosave, true },
                                 { combat_analysis, true },
                                 { water_color_cycling, true },
                                 { tutorial_hints, true },
                                 { show_fog_of_war, false } } },
    .cheat_options  = { .enabled = false },
    .colony_options = { .numbers = false } };
  REQUIRE( settings == expected );

  setup.difficulty                 = governor;
  setup.rules.ref_can_spawn_ships  = true;
  setup.rules.deadline_for_winning = 2000;
  settings.in_game_options.game_menu_options[combat_analysis] =
      false;
  settings.in_game_options.game_menu_options[show_fog_of_war] =
      true;

  f();
  expected = SettingsState{
    .game_setup_options =
        { .difficulty       = governor,
          .customized_rules = { .enable_war_of_succession =
                                    false,
                                .ref_can_spawn_ships     = true,
                                .withdraw_on_declaration = false,
                                .deadline_for_winning    = 2000,
                                .wagon_train_limit_mode =
                                    classic } },
    .in_game_options =
        { .game_menu_options = { { show_indian_moves, true },
                                 { show_foreign_moves, true },
                                 { fast_piece_slide, false },
                                 { end_of_turn, false },
                                 { autosave, true },
                                 { combat_analysis, true },
                                 { water_color_cycling, true },
                                 { tutorial_hints, false },
                                 { show_fog_of_war, false } } },
    .cheat_options  = { .enabled = false },
    .colony_options = { .numbers = false } };
  REQUIRE( settings == expected );
}

TEST_CASE(
    "[new-game] create_starting_units without a reachable "
    "lane" ) {
  world w;
  using enum e_unit_type;
  StartingUnits const units{
    .ship = caravel, .colonist = pioneer, .military = soldier };
  // Land blocks access to the only lane from the east.
  w.map_matrix()[3][0] = w.make_sea_lane();
  auto const result    = create_starting_units(
      w.ss(), w.default_player(), e_nation::english, units,
      w.map_matrix(), 3 );
  REQUIRE_FALSE( result.has_value() );
  REQUIRE( result.error().find( "english" ) != string::npos );
  REQUIRE( w.units().all().empty() );
}

TEST_CASE( "[new-game] create_starting_units" ) {
  world w;
  using enum e_unit_type;
  auto& map = w.map_matrix();
  StartingUnits units{
    .ship = caravel, .colonist = pioneer, .military = soldier };
  e_player owner  = e_player::english;
  e_nation nation = e_nation::english;
  gfx::point start{ .x = 6, .y = 3 };
  int turns = 2;
  SECTION( "standard English expedition" ) {
    map[3][6] = map[3][7] = w.make_sea_lane();
  }
  SECTION( "custom expedition on an entirely navigable row" ) {
    owner  = e_player::dutch;
    nation = e_nation::dutch;
    w.add_player( owner );
    units = { .ship     = merchantman,
              .colonist = hardy_pioneer,
              .military = veteran_soldier };
    start = { .x = 0, .y = 7 };
    turns = 4;
    for( auto& square : map[7] ) square = w.make_sea_lane();
  }
  auto& player      = *w.players().players[owner];
  auto const result = create_starting_units(
      w.ss(), player, nation, units, map, start.y );
  REQUIRE( result.has_value() );
  REQUIRE( *result == start );
  REQUIRE( w.units().all().size() == 3 );
  auto const ships = harbor_units_outbound( w.units(), owner );
  REQUIRE( ships.size() == 1 );
  auto const id    = ships.front();
  auto const& ship = w.units().unit_for( id );
  REQUIRE( ship.type() == units.ship );
  REQUIRE( ship.player_type() == owner );
  REQUIRE( w.units().maybe_coord_for( id ) == nothing );
  REQUIRE(
      w.units().maybe_harbor_view_state_of( id ) ==
      UnitOwnership::harbor{
        .port_status = PortStatus::outbound{ .turns = turns },
        .sailed_from = start } );

  auto const cargo = ship.cargo().units();
  REQUIRE( cargo.size() == 2 );
  REQUIRE( w.units().unit_for( cargo[0] ).type() ==
           units.colonist );
  REQUIRE( w.units().unit_for( cargo[1] ).type() ==
           units.military );
  for( auto const passenger : cargo ) {
    REQUIRE( w.units().holder_of( passenger ) == id );
    REQUIRE( w.units().unit_for( passenger ).player_type() ==
             owner );
  }
}

TEST_CASE( "[new-game] create_landview_state" ) {
  using enum e_nation;
  using enum e_player_control;
  NationsSetup setup;
  enum_map<e_nation, gfx::point> const starts{
    { english, { .x = 3, .y = 5 } },
    { french, { .x = 0, .y = 0 } },
    { spanish, { .x = 9, .y = 4 } },
    { dutch, { .x = 5, .y = 7 } },
  };
  LandViewState view;
  auto const check = [&] [[clang::noinline]] ( double const x,
                                               double const y ) {
    view.viewport.zoom = 2;
    create_landview_state( setup, starts, view );
    REQUIRE( view.viewport == Viewport{ .zoom     = 1,
                                        .center_x = x,
                                        .center_y = y } );
  };

  check( 0, 0 ); // No enabled nations.
  setup.nations[english] = NationSetup{ .control = ai };
  setup.nations[dutch]   = NationSetup{ .control = ai };
  check( 112, 176 ); // No humans, first enabled nation.
  setup.nations[spanish] = NationSetup{ .control = human };
  check( 304, 144 ); // Human between two AIs.
  setup.nations[french] = NationSetup{ .control = human };
  check( 16, 16 ); // First human, centered within tile (0,0).
  setup.nations[english] = nothing;
  setup.nations[french]  = nothing;
  setup.nations[spanish] = nothing;
  check( 176, 240 );
}

TEST_CASE( "[new-game] create_revolution_state" ) {
  world w;
  auto& player = w.default_player();
  using enum e_difficulty;
  auto check = [&]( e_difficulty const difficulty,
                    ExpeditionaryForce const expected ) {
    CAPTURE( difficulty );
    create_revolution_state( difficulty, player );
    REQUIRE( player.revolution.expeditionary_force == expected );
  };
  // Regulars, cavalry, artillery and men-of-war.
  check( discoverer, { 15, 5, 2, 2 } );
  check( explorer, { 23, 10, 8, 5 } );
  check( conquistador, { 31, 15, 14, 8 } );
  check( governor, { 39, 20, 20, 11 } );
  check( viceroy, { 47, 25, 26, 14 } );
}

TEST_CASE( "[new-game] create_old_world_state" ) {
  world w;
  auto& player = w.default_player();
  OldWorldState old;
  old.taxes.tax_rate = 42;
  using enum e_unit_type;
  array<e_unit_type, 3> expected;
  using ::mock::matchers::Approx;
  auto draw = [&]( double const total, double const roll ) {
    w.rand()
        .EXPECT__uniform_double( 0, Approx( total, .01 ) )
        .returns( roll );
  };
  SECTION( "discoverer" ) {
    w.settings().game_setup_options.difficulty =
        e_difficulty::discoverer;
    draw( 9960, 0 );
    draw( 9960, 400 );
    draw( 9960, 1000 );
    expected = { petty_criminal, indentured_servant,
                 free_colonist };
  }
  SECTION( "higher difficulty changes the pool weights" ) {
    w.settings().game_setup_options.difficulty =
        e_difficulty::conquistador;
    draw( 6808.69, 500 );
    draw( 6808.69, 1100 );
    draw( 6808.69, 2500 );
    expected = { petty_criminal, indentured_servant,
                 free_colonist };
  }
  create_old_world_state( w.settings(), w.rand(), player, old );
  REQUIRE( old.immigration.immigrants_pool == expected );
  REQUIRE( old.taxes.tax_rate == 0 );
}

TEST_CASE( "[new-game] init_market_prices" ) {
  world w;
  w.add_player( e_player::dutch );
  auto& players = w.players();
  using enum e_commodity;
  enum_map<e_commodity, int> bids;
  auto bid = [&]( e_commodity const good, int const low,
                  int const high, int const price ) {
    w.rand().EXPECT__uniform_int( low, high ).returns( price );
    bids[good] = price;
  };
  bid( food, 0, 2, 0 );
  bid( sugar, 3, 6, 6 );
  bid( tobacco, 2, 4, 3 );
  bid( cotton, 1, 4, 1 );
  bid( furs, 3, 5, 5 );
  bid( lumber, 1, 1, 1 );
  bid( ore, 2, 5, 4 );
  bid( silver, 19, 19, 19 );
  bid( horses, 1, 2, 2 );
  bid( trade_goods, 1, 2, 1 );
  bid( tools, 1, 1, 1 );
  bid( muskets, 2, 2, 2 );

  enum_map<e_commodity, int> volumes;
  auto processed = [&]( e_commodity const good, int const volume,
                        int const price ) {
    w.rand().EXPECT__uniform_int( 425, 775 ).returns( volume );
    volumes[good] = volume;
    bids[good]    = price;
  };
  SECTION( "equal volumes give the target ask minus spread" ) {
    for( auto good : { rum, cigars, cloth, coats } )
      processed( good, 600, 11 );
  }
  SECTION( "unequal volumes, including both limits" ) {
    // Mean volume 600. Bid = floor(12 * 600 / volume) - 1.
    processed( rum, 425, 15 );
    processed( cigars, 500, 13 );
    processed( cloth, 700, 9 );
    processed( coats, 775, 8 );
  }

  init_market_prices( players, w.rand() );
  for( auto const good : refl::enum_values<e_commodity> ) {
    CAPTURE( good );
    REQUIRE( players.global_market_state.commodities[good]
                 .intrinsic_volume == volumes[good] );
    for( auto const nation :
         { e_nation::english, e_nation::dutch } ) {
      CAPTURE( nation );
      REQUIRE(
          players.old_world[nation].market.commodities[good] ==
          PlayerMarketItem{ .bid_price = bids[good] } );
    }
    for( auto const nation :
         { e_nation::french, e_nation::spanish } )
      REQUIRE(
          players.old_world[nation].market.commodities[good] ==
          PlayerMarketItem{} );
  }
}

} // namespace
} // namespace rn
