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
}

TEST_CASE( "[map-gen] enforce_left_right_sea_lane" ) {
  world w;
}

TEST_CASE( "[map-gen] derive_placement_seed" ) {
}

} // namespace
} // namespace rn
