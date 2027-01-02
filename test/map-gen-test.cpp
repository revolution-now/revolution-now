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
#include "test/mocks/irand.hpp"

// ss
#include "src/ss/key.rds.hpp"
#include "src/ss/map-matrix.hpp"
#include "src/ss/terrain.hpp"

// C++ standard library
#include <algorithm>

// Must be last.
#include "test/catch-common.hpp" // IWYU pragma: keep

namespace rn {
namespace {

using namespace std;

using ::gfx::point;
using ::gfx::size;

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
  auto const land = w.make_grassland();
  auto const sea  = w.make_ocean();
  MapMatrix m( { .w = 7, .h = 5 }, sea );
  m[0][0] = m[0][3] = m[2][1] = land;
  m[4][0] = w.make_terrain( e_terrain::arctic );
  m[0][6] = m[1][5] = land;
  m[4][5] = m[4][6] = land;
  m[3][2]           = w.make_sea_lane();
  auto expected     = m;
  expected[0][0] = expected[0][3] = expected[2][1] =
      expected[4][0]              = sea;
  remove_islands( m );
  REQUIRE( m == expected );
  remove_islands( m );
  REQUIRE( m == expected );

  MapMatrix single( { .w = 1, .h = 1 }, land );
  remove_islands( single );
  REQUIRE( single[0][0] == sea );
}

TEST_CASE( "[map-gen] remove_crosses" ) {
  world w;
  auto const land   = w.make_grassland();
  auto const sea    = w.make_ocean();
  auto const desert = w.make_terrain( e_terrain::desert );

  // Of the sixteen possible 2x2 patterns only the diagonals
  // should change. A single swap preserves both land tiles.
  for( int mask = 0; mask < 16; ++mask ) {
    CAPTURE( mask );
    MapMatrix m( { .w = 2, .h = 2 } );
    for( int i = 0; i < 4; ++i )
      m[i / 2][i % 2] = ( mask & ( 1 << i ) ) ? land : sea;
    auto const before = m;
    remove_crosses( m );
    if( mask == 6 || mask == 9 ) {
      REQUIRE( m != before );
      REQUIRE( count( m.data().begin(), m.data().end(), land ) ==
               2 );
      REQUIRE( m[0][0] != m[1][1] );
    } else {
      REQUIRE( m == before );
    }
  }

  // Compare surfaces, even when the biomes differ.
  MapMatrix m( 2, { land, desert, desert, land } );
  auto const before = m;
  remove_crosses( m );
  REQUIRE( m == before );
  m = MapMatrix( 2, { land, sea, sea, desert } );
  remove_crosses( m );
  REQUIRE( m[0][0].surface != m[1][1].surface );
  REQUIRE( count( m.data().begin(), m.data().end(), desert ) ==
           1 );
  REQUIRE( count( m.data().begin(), m.data().end(), land ) ==
           1 );

  // Fixing the first cross creates one in the row below.
  // The whole tile moves, including biome and sea lane data.
  auto const lane = w.make_sea_lane();
  // clang-format off
  m = MapMatrix( 4, {
    land, sea,    land, sea,
    sea,  desert, lane, land,
    lane, land,   sea,  desert,
  } );
  MapMatrix const expected( 4, {
    land,   sea,  land,   sea,
    desert, sea,  land,   lane,
    land,   lane, desert, sea,
  } );
  // clang-format on
  remove_crosses( m );
  REQUIRE( m == expected );

  // Exhaust every 3x3 layout, including overlapping crosses.
  for( int mask = 0; mask < 512; ++mask ) {
    CAPTURE( mask );
    m.reset( { .w = 3, .h = 3 } );
    for( int i = 0; i < 9; ++i )
      m[i / 3][i % 3] = ( mask & ( 1 << i ) ) ? land : sea;
    auto const original = m;
    remove_crosses( m );
    for( int y = 0; y < 3; ++y )
      REQUIRE( ranges::count( m[y], land ) ==
               ranges::count( original[y], land ) );
    for( int y = 0; y < 2; ++y )
      for( int x = 0; x < 2; ++x ) {
        bool const cross = m[y][x] == m[y + 1][x + 1] &&
                           m[y + 1][x] == m[y][x + 1] &&
                           m[y][x] != m[y][x + 1];
        REQUIRE_FALSE( cross );
      }
    auto const sanitized = m;
    remove_crosses( m );
    REQUIRE( m == sanitized );
  }

  for( int width : { 1, 3 } ) {
    MapMatrix line( width, { land, sea, land } );
    auto const original = line;
    remove_crosses( line );
    REQUIRE( line == original );
  }
}

TEST_CASE( "[map-gen] compute_land_zone" ) {
  auto check = []( int const width, int const left,
                   int const right ) {
    CAPTURE( width );
    gfx::rect const zone =
        compute_land_zone( { .w = width, .h = 17 } );
    REQUIRE( zone.left() == left );
    REQUIRE( zone.right() == right );
    REQUIRE( zone.top() == 0 );
    REQUIRE( zone.bottom() == 17 );
  };
  // Right is exclusive. The ocean margins grow at the rounding
  // thresholds and stop growing at the classic map size.
  check( 0, 0, 0 );
  check( 1, 0, 0 );
  check( 2, 1, 1 );
  check( 3, 1, 2 );
  check( 16, 1, 15 );
  check( 27, 1, 26 );
  check( 28, 1, 26 );
  check( 41, 1, 39 );
  check( 42, 2, 40 );
  check( 46, 2, 44 );
  check( 47, 2, 44 );
  check( 56, 2, 53 );
  check( 112, 2, 109 );
}

TEST_CASE( "[map-gen] reset_terrain" ) {
  world w;
  for( size const sz :
       { size{ .w = 8, .h = 8 }, size{ .w = 1, .h = 1 },
         size{ .w = 11, .h = 3 }, size{} } ) {
    CAPTURE( sz );
    w.map_matrix()[0][0] = w.make_sea_lane();
    reset_terrain( w.map_updater(), sz );
    REQUIRE( w.map_matrix().size() == sz );
    REQUIRE( w.map_matrix() == MapMatrix( sz ) );
  }
}

TEST_CASE( "[map-gen] place_arctic" ) {
  world w;
  MapMatrix m( { .w = 5, .h = 3 } );
  auto const land = MapSquare{ .surface = e_surface::land };
  SECTION( "rounded independently on each polar row" ) {
    expect_shuffle( w.rand(), { 4, 1, 3, 2, 0 } );
    expect_shuffle( w.rand(), { 2, 3, 0, 1, 4 } );
    REQUIRE( place_arctic( m, w.rand(), .5 ) == .6 );
    MapMatrix expected( m.size() );
    expected[0][4] = expected[0][1] = expected[0][3] = land;
    expected[2][2] = expected[2][3] = expected[2][0] = land;
    REQUIRE( m == expected );
  }
  SECTION( "zero density preserves existing land" ) {
    m[0][3]           = w.make_grassland();
    auto const before = m;
    expect_shuffle( w.rand(), { 0, 1, 2, 3, 4 } );
    expect_shuffle( w.rand(), { 0, 1, 2, 3, 4 } );
    REQUIRE( place_arctic( m, w.rand(), 0 ) == .1 );
    REQUIRE( m == before );
  }
  SECTION( "full density only affects the poles" ) {
    m.reset( { .w = 1, .h = 3 } );
    REQUIRE( place_arctic( m, w.rand(), 1 ) == 1 );
    REQUIRE( m[0][0] == land );
    REQUIRE( m[1][0] == MapSquare{} );
    REQUIRE( m[2][0] == land );
  }
  SECTION( "one shared polar row" ) {
    m.reset( { .w = 4, .h = 1 } );
    expect_shuffle( w.rand(), { 1, 2, 0, 3 } );
    REQUIRE( place_arctic( m, w.rand(), .25 ) == .25 );
    REQUIRE( m[0][1] == land );
  }
  SECTION( "empty map" ) {
    m.reset( {} );
    REQUIRE( place_arctic( m, w.rand(), 1 ) == 0 );
  }
}

TEST_CASE( "[map-gen] generate_proto_tiles" ) {
  world w;
  using dir         = gfx::e_cardinal_direction;
  auto& terrain     = w.terrain();
  auto const before = w.map_matrix();
  for( auto d : { dir::n, dir::s, dir::e, dir::w } )
    terrain.mutable_proto_square( d ) =
        w.make_terrain( e_terrain::mountains );
  generate_proto_tiles( terrain );
  auto const ice = w.make_terrain( e_terrain::arctic );
  REQUIRE( terrain.proto_square( dir::n ) == ice );
  REQUIRE( terrain.proto_square( dir::s ) == ice );
  REQUIRE( terrain.proto_square( dir::e ) == w.make_sea_lane() );
  REQUIRE( terrain.proto_square( dir::w ) == w.make_sea_lane() );
  REQUIRE( w.map_matrix() == before );
}

TEST_CASE( "[map-gen] add_lakes" ) {
  world w;
  auto const L = w.make_grassland();
  auto const O = w.make_ocean();
  SECTION( "swap a shuffled shore and inland tile" ) {
    MapMatrix m( 7, { O, L, L, L, L, L, O } );
    expect_shuffle( w.rand(), { 1, 0 } );
    expect_shuffle( w.rand(), { 1, 2, 0 } );
    add_lakes( m, w.rand(), 1 );
    REQUIRE( m == MapMatrix( 7, { O, L, L, O, L, L, L } ) );
  }
  SECTION( "count existing lake tiles toward the target" ) {
    MapMatrix m( 9, { O, L, L, O, O, L, L, L, O } );
    auto const before = m;
    for( int target : { 0, 1, 2 } ) {
      add_lakes( m, w.rand(), target );
      REQUIRE( m == before );
    }
    expect_shuffle( w.rand(), { 0, 1 } );
    add_lakes( m, w.rand(), 3 );
    REQUIRE( m ==
             MapMatrix( 9, { L, L, L, O, O, L, O, L, O } ) );
  }
  SECTION( "more lakes requested than inland tiles" ) {
    MapMatrix m( 5, { O, L, L, L, O } );
    expect_shuffle( w.rand(), { 0, 1 } );
    add_lakes( m, w.rand(), 10 );
    REQUIRE( m == MapMatrix( 5, { L, L, O, L, O } ) );
  }
  SECTION( "more inland sites than shore tiles" ) {
    MapMatrix m( 6, { O, L, L, L, L, L } );
    expect_shuffle( w.rand(), { 2, 0, 1 } );
    add_lakes( m, w.rand(), 8 );
    REQUIRE( m == MapMatrix( 6, { L, L, L, L, O, L } ) );
  }
  SECTION( "an edge tile cannot become an inland lake" ) {
    for( auto const& row :
         { vector{ O, L, L }, vector{ L, L, O } } ) {
      MapMatrix m( 3, vector( row ) );
      add_lakes( m, w.rand(), 1 );
      REQUIRE( m.data() == row );
    }
  }
  SECTION( "diagonal neighbors also exclude a lake site" ) {
    // clang-format off
    MapMatrix m( 5, {
      O, L, L, L, O,
      O, L, L, L, O,
      O, O, L, L, O,
    } );
    // clang-format on
    auto const before = m;
    // Only the center of the first row is inland.
    expect_shuffle( w.rand(), { 0, 1, 2, 3, 4, 5, 6 } );
    add_lakes( m, w.rand(), 2 );
    auto expected  = before;
    expected[0][0] = L;
    expected[0][2] = O;
    REQUIRE( m == expected );
  }
  SECTION( "no eligible pairs" ) {
    for( auto const& tiles : { vector{ O, O, O }, vector{ L },
                               vector{ O, L, O } } ) {
      MapMatrix m( int( tiles.size() ), vector( tiles ) );
      auto const before = m;
      add_lakes( m, w.rand(), 1 );
      REQUIRE( m == before );
    }
  }
}

TEST_CASE( "[map-gen] create_ocean_corridor" ) {
  world w;
  auto const land = w.make_grassland();
  auto const sea  = w.make_ocean();
  CorridorClearingSetup setup;
  setup.clearing_level.value    = 1;
  setup.clearing_rows_min.value = 1;
  setup.min_map_height.value    = 6;

  for( auto side : { e_corridor_location::north,
                     e_corridor_location::south } ) {
    setup.location = side;
    for( bool polar : { false, true } ) {
      CAPTURE( side, polar );
      auto check = [&]( int const height, int const rows ) {
        CAPTURE( height, rows );
        MapMatrix m( { .w = 5, .h = height }, land );
        auto expected = m;
        for( int i = 0; i < rows; ++i ) {
          int const offset = i + int( polar );
          int const y      = side == e_corridor_location::north
                                 ? offset
                                 : height - 1 - offset;
          for( int x = 0; x < 5; ++x ) expected[y][x] = sea;
        }
        create_ocean_corridor( setup, polar, m );
        REQUIRE( m == expected );
      };
      setup.clearing_rows_min.value = 1;
      check( 5, 0 );
      check( 6, 1 );
      check( 52, 1 );
      check( 53, 2 );
      check( 70, 2 );
      setup.clearing_rows_min.value = 0;
      check( 6, 0 );
      setup.clearing_rows_min.value = 3;
      check( 70, 3 );
      setup.clearing_rows_min.value = 10;
      check( 6, polar ? 4 : 6 );
    }
  }

  // Even a forced corridor cannot take either polar row.
  setup.min_map_height.value = 0;
  for( int height : { 1, 2 } ) {
    MapMatrix tiny( { .w = 3, .h = height }, land );
    auto const before = tiny;
    create_ocean_corridor( setup, true, tiny );
    REQUIRE( tiny == before );
  }

  // Diagonal water connects both edges even without a clear row.
  setup.location                = e_corridor_location::north;
  setup.clearing_rows_min.value = 1;
  setup.suppress_on_path_found  = true;
  MapMatrix m( { .w = 5, .h = 6 }, land );
  for( int x = 0; x < 5; ++x ) m[1 + x][x] = sea;
  auto const connected = m;
  create_ocean_corridor( setup, false, m );
  REQUIRE( m == connected );

  SECTION( "force clearing despite an existing path" ) {
    setup.suppress_on_path_found = false;
  }
  SECTION( "water at both edges without a path" ) {
    m[3][2] = land;
  }
  auto expected = m;
  for( int x = 0; x < 5; ++x ) expected[0][x] = sea;
  create_ocean_corridor( setup, false, m );
  REQUIRE( m == expected );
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
      point const p{ .x = x, .y = y };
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
  MapSquare const sea  = w.make_ocean();
  MapSquare const land = w.make_grassland();
  MapSquare pacific    = sea;
  pacific.pacific      = true;
  MapSquare lane       = w.make_sea_lane();
  lane.pacific         = true;

  // Stop independently at the first land in each row or at
  // the midpoint. A sea lane can be part of the Pacific.
  // clang-format off
  MapMatrix m( 6, {
    w.make_sea_lane(), sea,  sea, sea, sea,  sea,
    land,              sea,  sea, sea, sea,  sea,
    sea,               land, sea, land,sea,  sea,
    sea,               sea,  sea, sea, land, sea,
  } );
  MapMatrix const expected( 6, {
    lane,    pacific, pacific, sea,  sea,  sea,
    land,    sea,     sea,     sea,  sea,  sea,
    pacific, land,    sea,     land, sea,  sea,
    pacific, pacific, pacific, sea,  land, sea,
  } );
  // clang-format on
  place_pacific_ocean( m );
  REQUIRE( m == expected );
  place_pacific_ocean( m );
  REQUIRE( m == expected );

  MapMatrix odd( 5, { sea, sea, sea, sea, sea } );
  place_pacific_ocean( odd );
  REQUIRE( odd ==
           MapMatrix( 5, { pacific, pacific, sea, sea, sea } ) );
  MapMatrix single( 1, { sea } );
  place_pacific_ocean( single );
  REQUIRE( single[0][0] == sea );
}

TEST_CASE( "[map-gen] enforce_left_right_sea_lane" ) {
  world w;

  // Finalizing the lanes must preserve existing ocean features
  // and discard land-only features when converting land.
  MapMatrix coast( { .w = 3, .h = 2 } );
  coast[0][0].pacific         = true;
  coast[0][0].ground_resource = e_natural_resource::fish;
  coast[0][2].river           = e_river::major;
  coast[1][0]    = w.make_terrain( e_terrain::conifer );
  coast[1][2]    = w.make_terrain( e_terrain::mountains );
  auto finalized = coast;
  finalized[0][0].sea_lane = finalized[0][2].sea_lane = true;
  finalized[1][0] = finalized[1][2] = w.make_sea_lane();
  enforce_left_right_sea_lane( coast );
  REQUIRE( coast == finalized );
  enforce_left_right_sea_lane( coast );
  REQUIRE( coast == finalized );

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
  BonusesSetup setup;
  setup.seed.e1 = 2;
  setup.enabled = false;
  REQUIRE( derive_placement_seed( setup ) == 0 );

  // The mixed low word for this seed is 0xc306. Clear the
  // sign bit without consuming the original exchange key.
  setup.enabled       = true;
  auto const original = setup;
  REQUIRE( derive_placement_seed( setup ) == 17158 );
  REQUIRE( setup == original );
  REQUIRE( derive_placement_seed( setup ) == 17158 );

  // A zero word must not disable bonuses when enabled.
  setup.seed = {};
  REQUIRE( derive_placement_seed( setup ) == 1 );
  setup.seed.e1 = 21531;
  REQUIRE( derive_placement_seed( setup ) == 0x7fff );
}

TEST_CASE( "[map-gen] place_bonuses" ) {
  world w;
  using enum e_natural_resource;
  auto const grass  = w.make_grassland();
  auto const forest = w.make_terrain( e_terrain::conifer );
  auto const sea    = w.make_ocean();
  auto const ice    = w.make_terrain( e_terrain::arctic );

  SECTION( "zero seed disables all three distributions" ) {
    MapMatrix m( { .w = 16, .h = 8 }, forest );
    auto const before = m;
    place_bonuses( m, 0 );
    REQUIRE( m == before );
  }

  // Candidate coordinates from the reference distributions in
  // bonuses-test.cpp. Vary terrain without moving the candi-
  // dates.
  SECTION( "rumors skip water and arctic land" ) {
    MapMatrix m( { .w = 28, .h = 4 }, grass );
    m[0][10] = sea;
    m[1][27] = ice;
    m[2][1]  = forest;
    place_bonuses( m, 3 );
    vector<point> found;
    m.apply( [&]( MapSquare const& s, point const p ) {
      if( s.lost_city_rumor ) found.push_back( p );
    } );
    vector<point> const expected{ { .x = 1, .y = 2 },
                                  { .x = 18, .y = 2 },
                                  { .x = 7, .y = 3 },
                                  { .x = 24, .y = 3 } };
    REQUIRE( found == expected );
  }

  SECTION(
      "ground resources include the terrain under forests" ) {
    MapMatrix m( { .w = 30, .h = 2 }, grass );
    m[0][5]  = forest;
    m[0][12] = w.make_terrain( e_terrain::hills );
    m[0][22] = w.make_terrain( e_terrain::mountains );
    m[0][29] = ice;
    m[1][16] = w.make_terrain( e_terrain::plains );
    place_bonuses( m, 2 );
    REQUIRE( m[0][5].ground_resource == tobacco );
    REQUIRE( m[0][5].overlay == e_land_overlay::forest );
    REQUIRE( m[0][12].ground_resource == ore );
    REQUIRE( m[0][22].ground_resource == silver );
    REQUIRE( m[0][29].ground_resource == nothing );
    REQUIRE( m[1][10].ground_resource == tobacco );
    REQUIRE( m[1][16].ground_resource == wheat );
    REQUIRE( m[0][4].ground_resource == nothing );
  }

  SECTION( "forest resources require forest cover" ) {
    MapMatrix m( { .w = 21, .h = 1 }, grass );
    m[0][3]  = forest;
    m[0][4]  = forest;
    m[0][20] = sea;
    place_bonuses( m, 1 );
    REQUIRE( m[0][3].forest_resource == tree );
    REQUIRE( m[0][4].forest_resource == nothing );
    REQUIRE( m[0][13].forest_resource == nothing );
    REQUIRE( m[0][20].forest_resource == nothing );
  }

  SECTION(
      "fish need land within two tiles, including diagonals" ) {
    MapMatrix m( { .w = 23, .h = 4 }, sea );
    m[2][3]  = grass;
    m[3][12] = grass;
    m[0][21] = grass;
    place_bonuses( m, 2 );
    REQUIRE( m[0][5].ground_resource == fish );
    REQUIRE( m[0][12].ground_resource == nothing );
    REQUIRE( m[0][22].ground_resource == fish );
    REQUIRE( m[0][4].ground_resource == nothing );
  }
}

} // namespace
} // namespace rn
