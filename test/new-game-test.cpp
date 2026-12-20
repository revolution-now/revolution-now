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

// ss
#include "src/ss/key.rds.hpp"
#include "src/ss/options.rds.hpp"
#include "src/ss/settings.rds.hpp"

// refl
#include "src/refl/to-str.hpp"

// base
#include "src/base/to-str-ext-std.hpp"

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

  // sort: { 34, 52, 16 }
  // part: { 34, 52, 16 }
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

  expected = {
    { english, 27 },
    { french, 41 },
    { spanish, 55 },
    { dutch, 13 },
  };
  expect_shuffle( rand, { 0, 1, 2, 3 } );
  REQUIRE( f() == expected );

  // sort:      { 41, 27, 55, 13 }
  // partition: { 55, 13, 41, 27 }
  // human:     { 55, 13, 41     }
  // english:   { 55, 13         }
  // spanish:   { 55             }
  // dutch:     {                }
  expected = {
    { english, 41 },
    { french, 27 },
    { spanish, 13 },
    { dutch, 55 },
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

  // sort:      { 13, 27, 41, 55 }
  // partition: { 13, 27, 41, 55 }
  expected = {
    { english, 27 },
    { french, 55 },
    { spanish, 41 },
    { dutch, 13 },
  };
  expect_shuffle( rand, { 0, 1, 2, 3 } );
  REQUIRE( f() == expected );

  // sort:      { 41, 27, 55, 13 }
  // partition: { 41, 27, 55, 13 }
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

  // sort:      { 13, 27, 41, 55 }
  // partition: { 13, 27, 41, 55 }
  expected = {
    { english, 55 },
    { french, 41 },
    { spanish, 27 },
    { dutch, 13 },
  };
  expect_shuffle( rand, { 0, 1, 2, 3 } );
  REQUIRE( f() == expected );

  // sort:      { 41, 27, 55, 13 }
  // partition: { 41, 27, 55, 13 }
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
}

TEST_CASE( "[new-game] create_settings_state" ) {
  GameSettingsSetup setup;
  SettingsState settings, expected;

  auto const f = [&] [[clang::noinline]] {
    settings = {};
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

TEST_CASE( "[new-game] create_starting_units" ) {
  world w;
}

TEST_CASE( "[new-game] create_landview_state" ) {
  world w;
}

TEST_CASE( "[new-game] create_revolution_state" ) {
  world w;
}

TEST_CASE( "[new-game] create_old_world_state" ) {
  world w;
}

TEST_CASE( "[new-game] init_market_prices" ) {
  world w;
}

} // namespace
} // namespace rn
