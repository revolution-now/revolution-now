/****************************************************************
**biomes-test.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-02-13.
*
* Description: Unit tests for the biomes module.
*
*****************************************************************/
#include "test/testing.hpp"

// Under test.
#include "src/biomes.hpp"

// Testing.
#include "test/fake/world.hpp"
#include "test/mocks/irand.hpp"

// Revolution Now
#include "src/rand.hpp"
#include "src/terrain-mgr.hpp"

// ss
#include "src/ss/key.rds.hpp"
#include "src/ss/map-matrix.hpp"
#include "src/ss/ref.hpp"

// rcl
#include "src/rcl/golden.hpp"

// Must be last.
#include "test/catch-common.hpp" // IWYU pragma: keep

namespace rn {
namespace {

using namespace std;

using ::base::valid;
using ::gfx::point;
using ::rcl::Golden;

[[nodiscard]] rng::seed seed( string const& s ) {
  return rng::seed::from_string( s ).value();
};

/****************************************************************
** Data.
*****************************************************************/
GeneratedMapSetup const kSetup{
  .surface_generator =
      { .perlin_settings = { .land_form = { .scale = 12 } },
        .arctic          = { .enabled = true } },
  .elevation =
      { .seed = seed( "Xaf7b22fd14e0d515286ffb3e1df9c7e3" ),
        .parameters =
            { .mountain_range_seed_density = { .fraction =
                                                   .0033333333 },
              .mountain_range_size = { .fraction = 1.0 } } },
  .weather = { .temperature = { .value = 0 },
               .climate     = { .value = 0 } },
  .rivers =
      RiverSetup{
        .seed = seed( "Xac0304879ebe1280b0f9ca5e56f762fc" ),
        .parameters = { .min_length        = 4,
                        .density           = { .value = 1.0 },
                        .turning_frequency = { .probability =
                                                   0.60 },
                        .major_strength    = { .value = 1.0 },
                        .major_length = { .value = 1.0 } } },
  .biomes =
      { .seed = seed( "X48d55a01aef7295a21b2aabd78d68347" ),
        .parameters = { .temperature_noise = { .value = 1.0 },
                        .scatter_noise = { .value = 1.0 } } },
};

/****************************************************************
** Fake World Setup
*****************************************************************/
struct world : testing::World {
  world() {
    using enum e_player;
    add_player( english );
    set_default_player_type( english );
    set_default_player_as_human();
  }

  void create_12x18_map() {
    static MapSquare const _ = make_ocean();
    static MapSquare const x = { .surface = e_surface::land };
    // clang-format off
    vector<MapSquare> tiles{
      _,x,_,x,_,x,x,_,x,_,_,_,
      _,_,_,x,_,x,_,x,_,x,_,x,
      _,_,_,x,x,_,x,_,x,_,x,_,
      _,_,_,_,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,_,x,x,x,_,x,
      _,_,_,x,x,x,x,x,x,x,x,x,
      _,_,_,_,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,_,x,x,x,_,x,
      _,_,_,x,_,x,_,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,
      _,_,_,_,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,_,_,
      _,_,_,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,
    };
    // clang-format on
    build_map( std::move( tiles ), 12 );
  }

  void create_25x35_map() {
    static MapSquare const _ = make_ocean();
    static MapSquare const x = { .surface = e_surface::land };
    // clang-format off
    vector<MapSquare> tiles{
      _,x,_,x,_,x,x,_,x,_,_,_,x,x,x,_,x,_,_,x,_,_,x,_,x,
      _,_,_,x,_,x,_,x,_,x,_,x,_,x,x,x,x,x,_,x,x,x,_,x,_,
      _,_,_,x,x,_,x,_,x,_,x,_,x,_,x,_,x,x,x,x,_,x,x,_,x,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,x,x,x,_,x,x,x,_,x,x,_,_,x,x,x,_,x,x,_,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,_,x,x,x,_,x,x,_,_,x,x,x,_,x,x,x,x,x,_,
      _,_,_,x,_,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,x,_,_,_,_,_,x,x,_,
      _,_,_,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,
      _,_,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,x,x,x,_,x,x,x,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,_,x,x,_,x,x,x,x,x,x,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,_,x,x,x,_,x,_,_,_,x,x,_,x,x,x,_,x,x,_,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,_,_,_,_,x,x,x,x,x,_,x,x,_,x,_,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,
      _,_,_,x,x,x,x,x,x,x,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,
    };
    // clang-format on
    build_map( std::move( tiles ), 25 );
  }

  void create_56x70_map() {
    static MapSquare const _ = make_ocean();
    static MapSquare const x = { .surface = e_surface::land };
    // clang-format off
    vector<MapSquare> tiles{
      _,x,_,x,_,x,x,_,x,_,_,_,x,x,x,_,x,_,_,x,_,_,x,_,x,_,x,_,_,x,_,x,_,x,x,_,x,_,_,_,x,_,x,_,x,_,_,x,_,_,x,_,x,_,x,_,
      _,_,_,x,_,x,_,x,_,x,_,x,_,x,x,x,x,x,_,x,x,x,_,x,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
      _,_,_,x,x,_,x,_,x,_,x,_,x,_,x,_,x,x,x,x,_,x,x,_,x,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,_,x,x,x,_,x,x,_,_,x,x,x,_,x,x,_,x,x,x,_,_,_,_,_,_,x,x,x,_,x,x,x,_,x,x,x,_,x,x,x,_,x,x,_,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,_,x,x,x,_,x,x,_,_,x,x,x,_,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,_,x,x,x,_,x,x,_,_,x,x,x,_,x,x,x,x,x,_,_,_,_,
      _,_,_,x,_,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,_,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,x,_,_,_,_,_,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,x,_,_,_,_,_,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,x,x,x,_,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,x,x,x,_,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,_,x,x,_,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,x,x,_,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,_,x,x,x,_,x,_,_,_,x,x,_,x,x,x,_,x,x,_,x,x,x,_,_,_,_,_,_,_,x,x,x,_,x,_,_,_,x,x,_,x,x,x,_,x,x,_,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,_,_,_,_,x,x,x,x,x,_,x,x,_,x,_,x,x,x,_,_,_,_,_,_,x,x,x,x,_,_,_,_,x,x,_,x,x,_,x,x,_,x,_,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,x,_,x,x,x,x,x,x,x,x,x,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,x,x,x,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,_,x,x,x,_,x,x,_,_,x,x,x,_,x,x,_,x,x,x,_,_,_,_,_,_,x,x,x,_,x,x,x,_,x,x,x,_,x,x,x,_,x,x,_,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,_,x,x,x,_,x,x,_,_,x,x,x,_,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,_,x,x,x,_,x,x,_,_,x,x,x,_,x,x,x,x,x,_,_,_,_,
      _,_,_,x,_,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,_,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,x,_,_,_,_,_,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,x,_,_,_,_,_,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,x,x,x,_,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,_,x,x,x,_,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,_,x,x,_,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,_,x,x,_,x,x,x,x,x,x,_,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,_,x,x,x,_,x,_,_,_,x,x,_,x,x,x,_,x,x,_,x,x,x,_,_,_,_,_,_,_,x,x,x,_,x,_,_,_,x,x,_,x,x,x,_,x,x,_,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,x,x,x,x,_,_,_,_,x,x,x,x,x,_,x,x,_,x,_,x,x,x,_,_,_,_,_,_,x,x,x,x,_,_,_,_,x,x,_,x,x,_,x,x,_,x,_,x,x,x,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,_,_,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,
      _,_,_,x,x,x,x,x,x,x,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,_,_,_,x,x,x,x,x,x,x,x,_,x,x,x,x,x,x,x,x,x,x,x,x,x,_,_,_,
      _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,x,_,x,_,x,_,x,_,x,_,x,x,_,_,x,_,x,_,x,x,_,x,_,_,_,
      _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,x,x,x,x,x,x,_,x,_,x,x,_,x,x,_,x,x,x,x,_,x,_,_,_,_,
      _,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,x,_,x,_,_,x,_,x,_,x,x,_,x,x,x,_,x,_,x,_,_,_,_,_,
      _,_,x,_,_,x,x,_,x,_,_,x,_,_,x,_,x,_,_,x,_,x,_,x,x,_,x,_,_,_,x,_,_,x,x,_,x,_,_,x,_,x,x,_,x,_,_,x,_,x,_,x,x,_,x,_,
    };
    // clang-format on
    build_map( std::move( tiles ), 56 );
  }
};

/****************************************************************
** Test Cases
*****************************************************************/
TEST_CASE( "[biomes] TerrainGenerator::full (12x18)" ) {
  world w;
  w.create_12x18_map();

  Rand rand;
  auto setup = kSetup;
  setup.size = { .w = 12, .h = 18 };
  TerrainGenerator tg( w.map_matrix(), rand, setup );

  REQUIRE( tg.generate() == valid );

  Golden const gold( w.map_matrix(), "12x18" );
  REQUIRE( gold.is_golden() == base::valid );
}

TEST_CASE( "[biomes] TerrainGenerator::full (25x35)" ) {
  world w;
  w.create_25x35_map();

  Rand rand;
  auto setup = kSetup;
  setup.size = { .w = 25, .h = 35 };
  TerrainGenerator tg( w.map_matrix(), rand, setup );

  REQUIRE( tg.generate() == valid );

  Golden const gold( w.map_matrix(), "25x35" );
  REQUIRE( gold.is_golden() == base::valid );
}

TEST_CASE( "[biomes] TerrainGenerator::full (56x70)" ) {
  world w;
  w.create_56x70_map();

  Rand rand;
  auto setup = kSetup;
  setup.size = { .w = 56, .h = 70 };
  TerrainGenerator tg( w.map_matrix(), rand, setup );

  REQUIRE( tg.generate() == valid );

  Golden const gold( w.map_matrix(), "56x70" );
  REQUIRE( gold.is_golden() == base::valid );
}

} // namespace
} // namespace rn
