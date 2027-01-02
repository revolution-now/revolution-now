/****************************************************************
**classic-sav-test.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2023-11-13.
*
* Description: Unit tests for the classic-sav module.
*
*****************************************************************/
#include "terrain-enums.rds.hpp"
#include "test/testing.hpp"

// Under test.
#include "src/classic-sav.hpp"

// ss
#include "ss/root.rds.hpp"
#include "ss/terrain.rds.hpp"

// sav
#include "src/sav/bridge.hpp"
#include "src/sav/sav-struct.hpp"

// refl
#include "src/refl/to-str.hpp"

// base
#include "src/base/binary-data.hpp"
#include "src/base/scope-exit.hpp"

// C++ standard library
#include <chrono>

// Must be last.
#include "test/catch-common.hpp" // IWYU pragma: keep

namespace rn {
namespace {

using namespace std;

using ::base::FileBinaryIO;
using ::base::valid;
using ::testing::data_dir;

/****************************************************************
** Helpers.
*****************************************************************/
fs::path classic_sav_dir() {
  return data_dir() / "saves" / "classic";
}

fs::path classic_map_dir() { return classic_sav_dir() / "map"; }

/****************************************************************
** Test Cases
*****************************************************************/
TEST_CASE( "[classic-sav] load_classic_binary_map_file" ) {
  Coord coord;
  MapSquare expected;
  fs::path input;

  SECTION( "old" ) {
    // This one tests the original America map file that ships
    // with the game that uses the "old" (likely deprecated) en-
    // coding for forest tiles.
    input = classic_map_dir() / "AMER2.MP";
  }
  SECTION( "new" ) {
    // This one tests the original America map file that ships
    // with the game but that is loaded into the map editor and
    // then saved again so that it uses the "new" encoding for
    // forest tiles.
    input = classic_map_dir() / "AMER-NEW.MP";
  }

  MapMatrix m;
  REQUIRE( load_classic_binary_map_file( input, m ) == valid );

  coord    = { .x = 0, .y = 0 };
  expected = MapSquare{ .surface = e_surface::land,
                        .ground  = e_biome::tundra,
                        .overlay = e_land_overlay::hills };
  REQUIRE( m[coord] == expected );

  coord    = { .x = 23, .y = 19 };
  expected = MapSquare{ .surface = e_surface::land,
                        .ground  = e_biome::grassland,
                        .overlay = e_land_overlay::hills };
  REQUIRE( m[coord] == expected );

  coord    = { .x = 21, .y = 21 };
  expected = MapSquare{ .surface = e_surface::land,
                        .ground  = e_biome::prairie,
                        .overlay = e_land_overlay::forest,
                        .river   = e_river::major };
  REQUIRE( m[coord] == expected );

  coord    = { .x = 21, .y = 31 };
  expected = MapSquare{ .surface = e_surface::land,
                        .ground  = e_biome::swamp,
                        .overlay = e_land_overlay::forest };
  REQUIRE( m[coord] == expected );

  coord    = { .x = 27, .y = 20 };
  expected = MapSquare{ .surface = e_surface::land,
                        .ground  = e_biome::marsh,
                        .overlay = e_land_overlay::forest };
  REQUIRE( m[coord] == expected );

  coord    = { .x = 44, .y = 47 };
  expected = MapSquare{ .surface = e_surface::land,
                        .ground  = e_biome::marsh,
                        .river   = e_river::minor };
  REQUIRE( m[coord] == expected );

  coord    = { .x = 7, .y = 14 };
  expected = MapSquare{ .surface = e_surface::land,
                        .ground  = e_biome::desert,
                        .overlay = e_land_overlay::mountains };
  REQUIRE( m[coord] == expected );

  coord    = { .x = 10, .y = 10 };
  expected = MapSquare{ .surface = e_surface::land,
                        .ground  = e_biome::plains };
  REQUIRE( m[coord] == expected );
}

TEST_CASE( "[classic-sav] load_classic_binary_sav_file" ) {
  fs::path const classic_dir = classic_sav_dir() / "1990s";
  fs::path const sav_path    = classic_dir / "COLONY00.SAV";

  RootState root;
  sav::ColonySAV sav, sav2;

  // TODO: Once the bridge is finished, remove this to enable
  // this test. Currently it fails on the validation phase in
  // load_classic_binary_sav_file because the bridge is incom-
  // plete.
  if constexpr( true ) return;

  auto const ok = load_classic_binary_sav_file( sav_path, root );
  REQUIRE( ok == valid );

  // ------------------------------------------------------------
  // Absolute tests.
  // ------------------------------------------------------------
  REQUIRE( root.colonies.all().size() == 30 );

  // ------------------------------------------------------------
  // Round trip test.
  // ------------------------------------------------------------
  bridge::IdMap dummy;
  CHECK_HAS_VALUE( bridge::convert_to_og( root, sav2, dummy ) );
  REQUIRE( sav2 == sav );
}

TEST_CASE( "[classic-sav] save_classic_binary_map_file" ) {
  MapMatrix map;
  fs::path const input = classic_map_dir() / "AMER2.MP";
  REQUIRE( load_classic_binary_map_file( input, map ) == valid );

  // Edit a plains tile so the saved map differs from the input.
  Coord const tile{ .x = 10, .y = 10 };
  map[tile].overlay = e_land_overlay::forest;
  map[tile].river   = e_river::minor;

  auto const stamp =
      chrono::steady_clock::now().time_since_epoch().count();
  fs::path const dir =
      fs::temp_directory_path() /
      ( "rn-classic-map-" + std::to_string( stamp ) );
  REQUIRE( fs::create_directory( dir ) );
  fs::path const output = dir / "edited.MP";
  SCOPE_EXIT {
    error_code ec;
    fs::remove( output, ec );
    fs::remove( dir, ec );
  };

  // A missing parent directory should produce a write error.
  REQUIRE_FALSE( save_classic_binary_map_file(
                     dir / "missing" / "edited.MP", map ) ==
                 valid );

  REQUIRE( save_classic_binary_map_file( output, map ) ==
           valid );

  // The writer can change the forest encoding, so compare the
  // decoded terrain instead of the file bytes.
  MapMatrix reloaded;
  REQUIRE( load_classic_binary_map_file( output, reloaded ) ==
           valid );
  REQUIRE( reloaded == map );

  // The classic format cannot encode a minor river on mountains.
  map[tile].overlay = e_land_overlay::mountains;
  REQUIRE_FALSE( save_classic_binary_map_file( output, map ) ==
                 valid );
}

} // namespace
} // namespace rn
