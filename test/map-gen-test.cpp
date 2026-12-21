/****************************************************************
**map-gen-test.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-01-03.
*
* Description: Unit tests for the map-gen module.
*
*****************************************************************/
#include "test/testing.hpp"

// Under test.
#include "src/map-gen.hpp"

// Testing.
#include "test/fake/world.hpp"

// ss
#include "src/ss/map-matrix.hpp"

// Must be last.
#include "test/catch-common.hpp" // IWYU pragma: keep

namespace rn {
namespace {

using namespace std;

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
TEST_CASE( "[map-gen] remove_islands" ) {
  world w;
}

TEST_CASE( "[map-gen] remove_crosses" ) {
  world w;
}

TEST_CASE( "[map-gen] compute_land_zone" ) {
  world w;
}

TEST_CASE( "[map-gen] reset_terrain" ) {
  world w;
}

TEST_CASE( "[map-gen] place_arctic" ) {
  world w;
}

TEST_CASE( "[map-gen] generate_proto_tiles" ) {
  world w;
}

TEST_CASE( "[map-gen] add_lakes" ) {
  world w;
}

TEST_CASE( "[map-gen] create_ocean_corridor" ) {
  world w;
}

TEST_CASE( "[map-gen] place_sea_lane" ) {
  world w;

  vector<MapSquare> tiles, expected;

  static MapSquare const _ = w.make_ocean();
  static MapSquare const S = w.make_sea_lane();
  static MapSquare const o = w.make_grassland();

  // clang-format off
  tiles = {
  /*0 1 2 3 4 5 6 7 8 9 a b c d e f*/
    _,_,o,_,o,_,_,o,o,o,_,_,o,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,o,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,o,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,o,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,o,o,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,o,o,o,o,_,_,_,
    _,_,_,_,_,_,_,_,_,_,o,_,_,_,_,_,
    _,_,_,_,_,_,_,o,o,o,o,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,o,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,o,o,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,o,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,o,o,o,_,_,_,_,_,
    _,_,_,_,_,_,o,o,o,o,o,o,_,_,_,_,
    _,_,_,_,_,_,_,o,o,_,o,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,o,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,o,o,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,o,o,o,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,o,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,o,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
    _,_,o,o,_,o,_,o,_,_,_,o,_,o,o,_,
  /*0 1 2 3 4 5 6 7 8 9 a b c d e f*/
  };
  // clang-format on
  w.build_map( std::move( tiles ), 16 );

  // clang-format off
  expected = {
  /*0 1 2 3 4 5 6 7 8 9 a b c d e f*/
    S,_,o,_,o,_,_,o,o,o,_,_,o,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,S,S,S,S,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,S,S,
    S,o,_,_,_,_,_,_,_,_,_,_,_,_,S,S,
    S,o,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,o,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,o,o,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,o,o,o,o,_,_,S,
    S,_,_,_,_,_,_,_,_,_,o,_,_,_,_,S,
    S,_,_,_,_,_,_,o,o,o,o,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,S,S,
    S,_,_,_,_,_,_,_,S,S,S,S,S,S,S,S,
    S,_,_,_,_,_,_,_,S,S,S,S,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,_,o,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,o,o,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,_,S,S,S,S,S,S,S,S,
    S,_,_,_,_,_,_,_,S,S,S,S,S,S,S,S,
    S,_,_,_,_,_,_,_,S,S,S,S,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,o,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,o,o,o,_,_,_,_,S,
    S,_,_,_,_,_,o,o,o,o,o,o,_,_,_,S,
    S,_,_,_,_,_,_,o,o,_,o,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,o,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,S,S,
    S,_,_,_,_,_,_,_,_,S,S,S,S,S,S,S,
    S,_,_,o,o,_,_,_,_,S,S,S,S,S,S,S,
    S,_,_,o,o,o,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,o,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,o,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,S,S,S,S,S,S,S,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,_,_,_,_,_,_,_,_,_,_,_,_,_,S,
    S,_,o,o,_,o,_,o,_,_,_,o,_,o,o,S,
  /*0 1 2 3 4 5 6 7 8 9 a b c d e f*/
  };
  // clang-format on

  place_sea_lane( w.map_matrix() );
#if 0
  for( int y = 0; y < w.map_matrix().size().h; ++y ) {
    for( int x = 0; x < w.map_matrix().size().w; ++x ) {
      gfx::point const p{ .x = x, .y = y };
      INFO( format( "p={}", p ) );
      REQUIRE( w.map_matrix()[p] == expected[y * 16 + x] );
    }
  }
#endif
  REQUIRE( w.map_matrix().data() == expected );

  // Just make sure it works with small maps.

  // clang-format off
  tiles = {
  /*0 1 2 3*/
    _,_,_,_,
    _,_,o,_,
    _,_,_,_,
    _,_,_,_,
  /*0 1 2 3*/
  };
  // clang-format on
  w.build_map( std::move( tiles ), 4 );

  // clang-format off
  expected = {
  /*0 1 2 3*/
    S,_,_,S,
    S,_,o,S,
    S,_,_,S,
    S,_,_,S,
  /*0 1 2 3*/
  };
  // clang-format on

  place_sea_lane( w.map_matrix() );
  REQUIRE( w.map_matrix().data() == expected );
}

TEST_CASE( "[map-gen] place_pacific_ocean" ) {
  world w;
}

TEST_CASE( "[map-gen] enforce_left_right_sea_lane" ) {
  world w;

  vector<MapSquare> tiles, expected;

  static MapSquare const _ = w.make_ocean();
  static MapSquare const S = w.make_sea_lane();
  static MapSquare const o = w.make_grassland();

  // clang-format off
  tiles = {/*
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
    b*/ o,S,o,S,S,_,_,_, /*b
    c*/ _,S,S,S,S,o,_,_, /*c
    d*/ _,_,S,S,S,S,_,_, /*d
    e*/ _,_,_,_,_,_,_,S, /*e
        0 1 2 3 4 5 6 7
  */};
  // clang-format on
  w.build_map( std::move( tiles ), 8 );

  // clang-format off
  expected = {/*
        0 1 2 3 4 5 6 7
    0*/ S,S,S,S,S,S,S,S, /*0
    1*/ S,S,S,S,o,S,S,S, /*1
    2*/ S,_,o,S,S,_,S,S, /*2
    3*/ S,_,S,S,_,_,o,S, /*3
    4*/ S,_,_,_,_,_,_,S, /*4
    5*/ S,_,_,o,_,_,_,S, /*5
    6*/ S,_,_,o,_,S,S,S, /*6
    7*/ S,_,_,_,_,o,S,S, /*7
    8*/ S,o,o,_,_,_,S,S, /*8
    9*/ S,S,S,S,S,S,S,S, /*9
    a*/ S,_,S,_,_,o,o,S, /*a
    b*/ S,S,o,S,S,_,_,S, /*b
    c*/ S,S,S,S,S,o,_,S, /*c
    d*/ S,_,S,S,S,S,_,S, /*d
    e*/ S,_,_,_,_,_,_,S, /*e
        0 1 2 3 4 5 6 7
  */};
  // clang-format on

  enforce_left_right_sea_lane( w.map_matrix() );
  REQUIRE( w.map_matrix().data() == expected );

  // clang-format off
  tiles = {/*
        0 1 2
    0*/ S,S,S, /*0
    1*/ _,S,S, /*1
    2*/ S,_,o, /*2
    3*/ S,_,S, /*3
    4*/ _,_,_, /*4
    5*/ S,_,_, /*5
    6*/ S,_,_, /*6
    7*/ S,_,_, /*7
    8*/ S,o,o, /*8
    9*/ _,S,S, /*9
    a*/ _,_,S, /*a
    b*/ o,S,o, /*b
    c*/ _,S,S, /*c
    d*/ _,_,S, /*d
    e*/ _,_,_, /*e
        0 1 2
  */};
  // clang-format on
  w.build_map( std::move( tiles ), 3 );

  // clang-format off
  expected = {/*
        0 1 2
    0*/ S,S,S, /*0
    1*/ S,S,S, /*1
    2*/ S,_,S, /*2
    3*/ S,_,S, /*3
    4*/ S,_,S, /*4
    5*/ S,_,S, /*5
    6*/ S,_,S, /*6
    7*/ S,_,S, /*7
    8*/ S,o,S, /*8
    9*/ S,S,S, /*9
    a*/ S,_,S, /*a
    b*/ S,S,S, /*b
    c*/ S,S,S, /*c
    d*/ S,_,S, /*d
    e*/ S,_,S, /*e
        0 1 2
  */};
  // clang-format on

  enforce_left_right_sea_lane( w.map_matrix() );
  REQUIRE( w.map_matrix().data() == expected );

  // clang-format off
  tiles = {/*
        0 1
    0*/ S,S, /*0
    1*/ _,S, /*1
    2*/ S,_, /*2
    3*/ S,_, /*3
    4*/ _,_, /*4
    5*/ S,_, /*5
    6*/ S,_, /*6
    7*/ S,_, /*7
    8*/ S,o, /*8
    9*/ _,S, /*9
    a*/ _,_, /*a
    b*/ o,S, /*b
    c*/ _,S, /*c
    d*/ _,_, /*d
    e*/ _,_, /*e
        0 1
  */};
  // clang-format on
  w.build_map( std::move( tiles ), 2 );

  // clang-format off
  expected = {/*
        0 1
    0*/ S,S, /*0
    1*/ S,S, /*1
    2*/ S,S, /*2
    3*/ S,S, /*3
    4*/ S,S, /*4
    5*/ S,S, /*5
    6*/ S,S, /*6
    7*/ S,S, /*7
    8*/ S,S, /*8
    9*/ S,S, /*9
    a*/ S,S, /*a
    b*/ S,S, /*b
    c*/ S,S, /*c
    d*/ S,S, /*d
    e*/ S,S, /*e
        0 1
  */};
  // clang-format on

  enforce_left_right_sea_lane( w.map_matrix() );
  REQUIRE( w.map_matrix().data() == expected );

  // clang-format off
  tiles = {/*
        0 1
    0*/ S,S, /*0
    1*/ _,S, /*1
        0 1
  */};
  // clang-format on
  w.build_map( std::move( tiles ), 2 );

  // clang-format off
  expected = {/*
        0 1
    0*/ S,S, /*0
    1*/ S,S, /*1
        0 1
  */};
  // clang-format on

  enforce_left_right_sea_lane( w.map_matrix() );
  REQUIRE( w.map_matrix().data() == expected );

  // clang-format off
  tiles = {/*
        0 1
    0*/ _,o, /*0
        0 1
  */};
  // clang-format on
  w.build_map( std::move( tiles ), 2 );

  // clang-format off
  expected = {/*
        0 1
    0*/ S,S, /*0
        0 1
  */};
  // clang-format on

  enforce_left_right_sea_lane( w.map_matrix() );
  REQUIRE( w.map_matrix().data() == expected );

  // clang-format off
  tiles = {/*
        0
    0*/ _, /*0
        0
  */};
  // clang-format on
  w.build_map( std::move( tiles ), 1 );

  // clang-format off
  expected = {/*
        0
    0*/ S, /*0
        0
  */};
  // clang-format on

  enforce_left_right_sea_lane( w.map_matrix() );
  REQUIRE( w.map_matrix().data() == expected );
}

TEST_CASE( "[map-gen] derive_placement_seed" ) {
}

TEST_CASE( "[map-gen] place_bonuses" ) {
}

} // namespace
} // namespace rn
