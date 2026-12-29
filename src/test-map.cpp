/****************************************************************
**test-map.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-01-04.
*
* Description: Generates maps for testing and prints them to the
*              console.
*
*****************************************************************/
#include "test-map.hpp"

// Revolution Now
#include "ascii-map.hpp"
#include "biomes.hpp"
#include "connectivity.hpp"
#include "create-game.hpp"
#include "game-setup.hpp"
#include "gnuplot.hpp"
#include "iengine.hpp"
#include "irand.hpp"
#include "map-stats.hpp"
#include "map-updater.hpp"
#include "perlin-map.hpp"
#include "terrain-enums.rds.hpp"
#include "terrain-mgr.hpp"

// config
#include "config/map-gen.rds.hpp"

// ss
#include "ss/ref.hpp"
#include "ss/root.hpp"

// sav
#include "sav/binary.hpp"
#include "sav/bridge.hpp"
#include "sav/map-file.hpp"

// rcl
#include "rcl/parse.hpp"

// cdr
#include "cdr/ext-base.hpp"
#include "cdr/ext-builtin.hpp"
#include "cdr/ext-std.hpp"

// refl
#include "refl/to-str.hpp"

// base
#include "base/env.hpp"
#include "base/keyval.hpp"
#include "base/logger.hpp"
#include "base/scope-exit.hpp"
#include "base/timer.hpp"
#include "base/to-str-ext-std.hpp"

// C++ standard library
#include <fstream>
#include <iostream>
#include <ranges>
#include <thread>

namespace rv = ::std::ranges::views;

namespace rn {

namespace {

using namespace std;

using ::base::function_ref;
using ::base::lookup;
using ::base::ScopedTimer;
using ::base::str_replace_all;
using ::gfx::point;
using ::gfx::size;
using ::refl::enum_map;
using ::refl::enum_values;

auto const& ascii_map_formatter = ascii_map_tribe_formatter;

/****************************************************************
** Helpers.
*****************************************************************/
template<typename T>
vector<T> chunk(
    vector<T>& in, int const n,
    function_ref<bool( T const& ) const> const filter =
        []( T const& ) { return true; } ) {
  CHECK_GE( n, 0 );
  int const take = std::min( n, int( ssize( in ) ) );
  vector<T> res;
  res.reserve( in.size() );
  while( !in.empty() && ssize( res ) < take ) {
    if( !filter( in.back() ) ) {
      in.pop_back();
      continue;
    }
    res.push_back( in.back() );
    in.pop_back();
  }
  return res;
}

string mode_name( ClassicGameSetupParamsCustom const params ) {
  string res;
  res.resize( 4 );
  switch( params.climate ) {
    case e_climate::dry:
      res[3] = 'T';
      break;
    case e_climate::arid:
      res[3] = 't';
      break;
    case e_climate::normal:
      res[3] = 'm';
      break;
    case e_climate::wet:
      res[3] = 'b';
      break;
    case e_climate::torrential:
      res[3] = 'B';
      break;
  }
  switch( params.temperature ) {
    case e_temperature::cold:
      res[2] = 'T';
      break;
    case e_temperature::cool:
      res[2] = 't';
      break;
    case e_temperature::temperate:
      res[2] = 'm';
      break;
    case e_temperature::warm:
      res[2] = 'b';
      break;
    case e_temperature::hot:
      res[2] = 'B';
      break;
  }
  switch( params.land_form ) {
    case e_land_form::isolated:
      res[1] = 'T';
      break;
    case e_land_form::archipelago:
      res[1] = 't';
      break;
    case e_land_form::normal:
      res[1] = 'm';
      break;
    case e_land_form::continents:
      res[1] = 'b';
      break;
    case e_land_form::supercontinents:
      res[1] = 'B';
      break;
  }
  switch( params.land_mass ) {
    case e_land_mass::tiny:
      res[0] = 'T';
      break;
    case e_land_mass::small:
      res[0] = 't';
      break;
    case e_land_mass::moderate:
      res[0] = 'm';
      break;
    case e_land_mass::large:
      res[0] = 'b';
      break;
    case e_land_mass::huge:
      res[0] = 'B';
      break;
  }
  return res;
}

string_view mode_name( e_land_mass const m,
                       e_land_form const f ) {
  switch( m ) {
    case e_land_mass::tiny:
      switch( f ) {
        case e_land_form::isolated:
          return "TTmm";
        case e_land_form::archipelago:
          return "Ttmm";
        case e_land_form::normal:
          return "Tmmm";
        case e_land_form::continents:
          return "Tbmm";
        case e_land_form::supercontinents:
          return "TBmm";
      }
      break;
    case e_land_mass::small:
      switch( f ) {
        case e_land_form::isolated:
          return "tTmm";
        case e_land_form::archipelago:
          return "ttmm";
        case e_land_form::normal:
          return "tmmm";
        case e_land_form::continents:
          return "tbmm";
        case e_land_form::supercontinents:
          return "tBmm";
      }
      break;
    case e_land_mass::moderate:
      switch( f ) {
        case e_land_form::isolated:
          return "mTmm";
        case e_land_form::archipelago:
          return "mtmm";
        case e_land_form::normal:
          return "mmmm";
        case e_land_form::continents:
          return "mbmm";
        case e_land_form::supercontinents:
          return "mBmm";
      }
      break;
    case e_land_mass::large:
      switch( f ) {
        case e_land_form::isolated:
          return "bTmm";
        case e_land_form::archipelago:
          return "btmm";
        case e_land_form::normal:
          return "bmmm";
        case e_land_form::continents:
          return "bbmm";
        case e_land_form::supercontinents:
          return "bBmm";
      }
      break;
    case e_land_mass::huge:
      switch( f ) {
        case e_land_form::isolated:
          return "BTmm";
        case e_land_form::archipelago:
          return "Btmm";
        case e_land_form::normal:
          return "Bmmm";
        case e_land_form::continents:
          return "Bbmm";
        case e_land_form::supercontinents:
          return "BBmm";
      }
      break;
  }
}

/****************************************************************
** Game/Map Generators.
*****************************************************************/
void generate_single_map_impl(
    IEngine& engine, SS& ss,
    function_ref<void( IRand&, ExchangeKey& ) const> const fn ) {
  TerrainConnectivity connectivity;
  NonRenderingMapUpdater non_rendering_map_updater(
      ss, connectivity );
  IRand& rand = engine.rand();

  // Need to reseed the engine because the previous generated map
  // may have seeded it.
  rand.reseed( rng::entropy::from_random_device() );

  // ------------------------------------------------------------
  // ExchangeKey
  // ------------------------------------------------------------
  ExchangeKey setup;
  fn( rand, setup );
  CHECK_HAS_VALUE( validate_game_key( setup ) );

  // ------------------------------------------------------------
  // Generate map.
  // ------------------------------------------------------------
  CHECK_HAS_VALUE( create_game_from_exchange_key(
      ss, rand, setup,
      ExchangeKeyGenerationMethod::user_generated{} ) );
}

void generate_single_map_key( IEngine& engine, SS& ss,
                              bool const reseed ) {
  auto const fn = [&]( IRand& rand, ExchangeKey& setup ) {
    load_testing_game_setup( setup );
    if( reseed )
      // Reseed all seeds in the structure, but keep all other
      // parameters the same.
      randomize_game_key_seeds( rand, setup );
  };
  generate_single_map_impl( engine, ss, fn );
}

[[maybe_unused]] void generate_single_map_new( IEngine& engine,
                                               SS& ss ) {
  auto const fn = [&]( IRand& rand, ExchangeKey& setup ) {
    ClassicGameSetupParamsCommon const params{
      .difficulty  = e_difficulty::conquistador,
      .player      = e_nation::english,
      .player_name = "David" };
    setup = create_default_game_key( rand, params );
  };
  generate_single_map_impl( engine, ss, fn );
}

[[maybe_unused]] void generate_single_map_custom(
    IEngine& engine, SS& ss,
    ClassicGameSetupParamsCustom const& custom ) {
  auto const fn = [&]( IRand& rand, ExchangeKey& setup ) {
    ClassicGameSetupParams const params{
      .common = { .difficulty  = e_difficulty::conquistador,
                  .player      = e_nation::english,
                  .player_name = "Conquistador David" },
      .custom = custom };
    setup = create_classic_customized_game_key( rand, params );
  };
  generate_single_map_impl( engine, ss, fn );
}

/****************************************************************
** Stats collectors.
*****************************************************************/
/****************************************************************
** Runners.
*****************************************************************/
[[maybe_unused]] void testing_map_gen_biome_density_stats(
    IEngine& engine ) {
  int constexpr kNumSamples = 2000;

  auto const generate =
      [&]( SS& ss, ClassicGameSetupParamsCustom const& custom ) {
        generate_single_map_custom( engine, ss, custom );
      };

  static auto constexpr kLandMass = {
    e_land_mass::small,
    e_land_mass::moderate,
    e_land_mass::large,
  };

  static auto constexpr kLandForm = {
    e_land_form::archipelago,
    e_land_form::normal,
    e_land_form::continents,
  };

  static auto constexpr kTemps = {
    e_temperature::cool,
    e_temperature::temperate,
    e_temperature::warm,
  };
  static auto constexpr kClimates = {
    e_climate::arid,
    e_climate::normal,
    e_climate::wet,
  };

  vector<ClassicGameSetupParamsCustom> configs;

  for( e_land_mass const land_mass : kLandMass )
    for( e_land_form const land_form : kLandForm )
      for( e_temperature const temperature : kTemps )
        for( e_climate const climate : kClimates )
          configs.push_back( ClassicGameSetupParamsCustom{
            .land_mass   = land_mass,
            .land_form   = land_form,
            .temperature = temperature,
            .climate     = climate } );

  UNWRAP_CHECK_T( auto const home, base::user_home_folder() );
  auto const has_empirical =
      [&]( ClassicGameSetupParamsCustom const& params ) -> bool {
    string const name( mode_name( params ) );
    fs::path const empirical_path = format(
        "{}/dev/revolution-now/tools/auto-measure/sav-stats/"
        "biomes/empirical/{}.rows.gnuplot",
        home, name );
    return fs::exists( empirical_path );
  };
  function_ref<bool( ClassicGameSetupParamsCustom const& ) const>
      filter = has_empirical;

  // Take by copy for lifetime reasons.
  auto const spawn =
      [&]( ClassicGameSetupParamsCustom const params ) {
        string const name( mode_name( params ) );
        auto const stats =
            create_biome_density_stats_collector( name );
        CHECK( stats );
        fmt::println( "generate for {}...", name );
        ScopedTimer const timer(
            format( "generate {} maps", kNumSamples ) );
        fmt::print( "\033[?25l" );
        SCOPE_EXIT { fmt::print( "\033[?25h" ); };
        for( int i = 0; i < kNumSamples; ++i ) {
          fmt::print( "  #{} ({:.3}%)          \r", i,
                      i * 100.0 / kNumSamples );
          SS ss;
          generate( ss, params );
          stats->collect( ss );
        }
        stats->summarize();
        stats->write();
      };

  int const cores = std::thread::hardware_concurrency();
  while( !configs.empty() ) {
    auto const grp = chunk( configs, cores, filter );
    vector<thread> ths;
    for( ClassicGameSetupParamsCustom const& params : grp )
      ths.emplace_back( [params, &spawn] { spawn( params ); } );
    for( thread& th : ths ) th.join();
  }
}

[[maybe_unused]] void testing_map_gen_land_density_stats(
    IEngine& engine ) {
  int constexpr kNumSamples = 2000;

  auto const generate =
      [&]( SS& ss, ClassicGameSetupParamsCustom const& custom ) {
        generate_single_map_custom( engine, ss, custom );
      };

  using M = e_land_mass;
  using F = e_land_form;

  static auto constexpr kModes = {
    // clang-format off
    tuple{ M::small,    F::archipelago     },
    tuple{ M::small,    F::normal          },
    tuple{ M::small,    F::continents      },
    tuple{ M::moderate, F::archipelago     },
    tuple{ M::moderate, F::normal          },
    tuple{ M::moderate, F::continents      },
    tuple{ M::large,    F::archipelago     },
    tuple{ M::large,    F::normal          },
    tuple{ M::large,    F::continents      },
    // clang-format on
  };

  auto const spawn =
      [&]( ClassicGameSetupParamsCustom const params ) {
        string const name( mode_name( params ) );
        auto const stats =
            create_land_density_stats_collector( name );
        fmt::println( "generating for {}...", name );
        fmt::print( "\033[?25l" );
        SCOPE_EXIT { fmt::print( "\033[?25h" ); };
        for( int i = 0; i < kNumSamples; ++i ) {
          fmt::print( "  #{} ({:.3}%)          \r", i,
                      i * 100.0 / kNumSamples );
          SS ss;
          generate( ss, params );
          stats->collect( ss );
        }
        stats->summarize();
        stats->write();
        fmt::print( "\n" );
      };

  vector<ClassicGameSetupParamsCustom> configs;

  for( auto const& [land_mass, land_form] : kModes )
    configs.push_back( {
      .land_mass   = land_mass,
      .land_form   = land_form,
      .temperature = e_temperature::temperate,
      .climate     = e_climate::normal,
    } );

  vector<thread> ths;

  int const cores = std::thread::hardware_concurrency();
  while( !configs.empty() ) {
    auto const grp = chunk( configs, cores );
    vector<thread> ths;
    for( ClassicGameSetupParamsCustom const& params : grp )
      ths.emplace_back( [params, &spawn] { spawn( params ); } );
    for( thread& th : ths ) th.join();
  }
}

[[maybe_unused]] void testing_map_gen_lake_stats(
    IEngine& engine ) {
  int constexpr kNumSamples = 10000;

  auto const generate =
      [&]( SS& ss, ClassicGameSetupParamsCustom const& custom ) {
        generate_single_map_custom( engine, ss, custom );
      };

  static auto constexpr kModes = {
    pair{ e_land_mass::small, e_land_form::archipelago },
    pair{ e_land_mass::moderate, e_land_form::normal },
    pair{ e_land_mass::large, e_land_form::continents },
    pair{ e_land_mass::moderate, e_land_form::archipelago },
    pair{ e_land_mass::moderate, e_land_form::continents },
    pair{ e_land_mass::small, e_land_form::normal },
    pair{ e_land_mass::large, e_land_form::normal },
    pair{ e_land_mass::small, e_land_form::continents },
    pair{ e_land_mass::large, e_land_form::archipelago },
  };

  vector<thread> ths;

  for( auto const& mode : kModes ) {
    ths.emplace_back( [mode, &generate] {
      auto const& [land_mass, land_form] = mode;
      string const name( mode_name( land_mass, land_form ) );
      auto const stats =
          create_lake_frequency_stats_collector( name );
      fmt::println( "generating for {}...", name );
      fmt::print( "\033[?25l" );
      for( int i = 0; i < kNumSamples; ++i ) {
        fmt::print( "  #{} ({:.3}%)          \r", i + 1,
                    i * 100.0 / kNumSamples );
        SS ss;
        generate( ss, { .land_mass   = land_mass,
                        .land_form   = land_form,
                        .temperature = e_temperature::temperate,
                        .climate     = e_climate::normal } );
        stats->collect( ss );
      }
      stats->summarize();
      stats->write();
      fmt::print( "\n" );
    } );
  }

  for( thread& th : ths ) th.join();
}

[[maybe_unused]] void testing_map_gen_river_stats(
    IEngine& engine ) {
  int constexpr kNumSamples = 10000;

  auto const generate =
      [&]( SS& ss, ClassicGameSetupParamsCustom const& custom ) {
        generate_single_map_custom( engine, ss, custom );
      };

  auto const generate_new = [&]( SS& ss ) {
    generate_single_map_new( engine, ss );
  };

  bool const kDoCustom = true;
  bool const kDoNew    = true;

  vector<thread> ths;

  if( kDoCustom ) {
    using C = e_climate;
    using M = e_land_mass;
    using F = e_land_form;

    static auto constexpr kModes = {
      // clang-format off
      tuple{ M::large,     F::continents,   C::arid,    .10 },
      tuple{ M::large,     F::continents,   C::normal,  .10 },
      tuple{ M::large,     F::continents,   C::wet,     .10 },
      tuple{ M::large,     F::normal,       C::normal,  .10 },
      tuple{ M::moderate,  F::archipelago,  C::arid,    .10 },
      tuple{ M::moderate,  F::archipelago,  C::normal,  .10 },
      tuple{ M::moderate,  F::archipelago,  C::wet,     .10 },
      tuple{ M::moderate,  F::continents,   C::arid,    .10 },
      tuple{ M::moderate,  F::continents,   C::normal,  .10 },
      tuple{ M::moderate,  F::continents,   C::wet,     .10 },
      tuple{ M::moderate,  F::normal,       C::arid,    .10 },
      tuple{ M::moderate,  F::normal,       C::normal,  .10 },
      tuple{ M::moderate,  F::normal,       C::wet,     .10 },
      tuple{ M::small,     F::archipelago,  C::normal,  .10 },
      tuple{ M::small,     F::normal,       C::normal,  .10 },
      // clang-format on
    };

    for( auto const& tpl : kModes ) {
      ths.emplace_back( [tpl, &generate] {
        auto const [land_mass, land_form, climate, tolerance] =
            tpl;
        ClassicGameSetupParamsCustom const params{
          .land_mass   = land_mass,
          .land_form   = land_form,
          .temperature = e_temperature::temperate,
          .climate     = climate };
        string const name = mode_name( params );
        auto const stats =
            create_river_stats_collector( name, tolerance );
        fmt::println( "generating for {}...", name );
        fmt::print( "\033[?25l" );
        SCOPE_EXIT { fmt::print( "\033[?25h" ); };
        for( int i = 0; i < kNumSamples; ++i ) {
          fmt::print( "  #{} ({:.3}%)          \r", i + 1,
                      i * 100.0 / kNumSamples );
          SS ss;
          generate( ss, params );
          stats->collect( ss );
        }
        stats->summarize();
        stats->write();
      } );
    }
  }

  if( kDoNew ) {
    ths.emplace_back( [&generate_new] {
      string const name = "new";
      auto const stats =
          create_river_stats_collector( name, .05 );
      fmt::println( "generating for {}...", name );
      fmt::print( "\033[?25l" );
      SCOPE_EXIT { fmt::print( "\033[?25h" ); };
      for( int i = 0; i < kNumSamples; ++i ) {
        fmt::print( "  #{} ({:.3}%)          \r", i + 1,
                    i * 100.0 / kNumSamples );
        SS ss;
        generate_new( ss );
        stats->collect( ss );
      }
      stats->summarize();
      stats->write();
    } );
  }

  for( thread& th : ths ) th.join();
}

[[maybe_unused]] void testing_map_gen_native_stats(
    IEngine& engine ) {
  int constexpr kNumSamples = 2000;

  auto const generate =
      [&]( SS& ss, ClassicGameSetupParamsCustom const& custom ) {
        generate_single_map_custom( engine, ss, custom );
      };

  vector<thread> ths;

  using C = e_climate;
  using T = e_temperature;
  using M = e_land_mass;
  using F = e_land_form;

  static auto constexpr kModes = {
    // clang-format off
    tuple{ M::small,    F::archipelago, T::temperate, C::normal },
    tuple{ M::moderate, F::normal,      T::temperate, C::normal },
    tuple{ M::large,    F::continents,  T::temperate, C::normal },
    // clang-format on
  };

  for( auto const& tpl : kModes ) {
    ths.emplace_back( [tpl, &generate] {
      auto const [land_mass, land_form, temperature, climate] =
          tpl;
      ClassicGameSetupParamsCustom const params{
        .land_mass   = land_mass,
        .land_form   = land_form,
        .temperature = temperature,
        .climate     = climate };
      string const name = mode_name( params );
      auto const stats  = create_native_stats_collector( name );
      fmt::println( "generating for {}...", name );
      fmt::print( "\033[?25l" );
      SCOPE_EXIT { fmt::print( "\033[?25h" ); };
      for( int i = 0; i < kNumSamples; ++i ) {
        fmt::print( "  #{} ({:.3}%)          \r", i + 1,
                    i * 100.0 / kNumSamples );
        SS ss;
        generate( ss, params );
        stats->collect( ss );
      }
      stats->summarize();
      stats->write();
    } );
  }

  for( thread& th : ths ) th.join();
}

[[maybe_unused]] void testing_map_gen_formation_stats(
    IEngine& engine ) {
  static int constexpr kNumSamples = 10000;

  auto const generate =
      [&]( SS& ss, ClassicGameSetupParamsCustom const& custom ) {
        generate_single_map_custom( engine, ss, custom );
      };

  using M = e_land_mass;
  using F = e_land_form;
  using T = e_temperature;
  using C = e_climate;

  static auto constexpr kModes = {
    // clang-format off
    tuple{ M::small,    F::archipelago, T::temperate, C::normal },
    tuple{ M::small,    F::normal,      T::temperate, C::normal },
    tuple{ M::small,    F::continents,  T::temperate, C::normal },
    tuple{ M::moderate, F::archipelago, T::temperate, C::normal },
    tuple{ M::moderate, F::normal,      T::temperate, C::normal },
    tuple{ M::moderate, F::continents,  T::temperate, C::normal },
    tuple{ M::large,    F::archipelago, T::temperate, C::normal },
    tuple{ M::large,    F::normal,      T::temperate, C::normal },
    tuple{ M::large,    F::continents,  T::temperate, C::normal },
    tuple{ M::large,    F::continents,  T::cool,      C::arid   },
    tuple{ M::large,    F::continents,  T::temperate, C::arid   },
    tuple{ M::large,    F::continents,  T::warm,      C::arid   },
    tuple{ M::large,    F::continents,  T::cool,      C::normal },
    tuple{ M::large,    F::continents,  T::temperate, C::normal },
    tuple{ M::large,    F::continents,  T::warm,      C::normal },
    tuple{ M::large,    F::continents,  T::cool,      C::wet    },
    tuple{ M::large,    F::continents,  T::temperate, C::wet    },
    tuple{ M::large,    F::continents,  T::warm,      C::wet    },
    // clang-format on
  };

  vector<thread> ths;

  for( auto const& mode : kModes ) {
    ths.emplace_back( [mode, &generate] {
      auto const& [land_mass, land_form, temperature, climate] =
          mode;
      ClassicGameSetupParamsCustom const params{
        .land_mass   = land_mass,
        .land_form   = land_form,
        .temperature = temperature,
        .climate     = climate };
      string const name( mode_name( params ) );
      auto const stats =
          create_formations_stats_collector( name );
      CHECK( stats );
      fmt::println( "generate for {}...", name );
      ScopedTimer const timer(
          format( "generate {} maps", kNumSamples ) );
      fmt::print( "\033[?25l" );
      SCOPE_EXIT { fmt::print( "\033[?25h" ); };
      for( int i = 0; i < kNumSamples; ++i ) {
        fmt::print( "  #{} ({:.3}%)          \r", i + 1,
                    i * 100.0 / kNumSamples );
        SS ss;
        generate( ss, params );
        stats->collect( ss );
      }
      stats->summarize();
      stats->write();
      fmt::print( "\n" );
    } );
  }

  for( thread& th : ths ) th.join();
}

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
void load_testing_game_setup( ExchangeKey& setup ) {
  UNWRAP_CHECK_T( rcl::doc const& doc,
                  rcl::parse_file( "keys/game-exchange-key.rcl",
                                   rcl::ProcessingOptions{} ) );
  cdr::converter::options const options{
    .allow_unrecognized_fields        = true,
    .default_construct_missing_fields = false,
  };
  UNWRAP_CHECK_T(
      setup, cdr::run_conversion_from_canonical<ExchangeKey>(
                 doc.top_val(), options ) );
  CHECK_HAS_VALUE( validate_game_key( setup ) );
}

void testing_map_gen_key( IEngine& engine, bool const reseed ) {
  SS ss;
  generate_single_map_key( engine, ss, reseed );
  print_ascii_map( ascii_map_formatter( ss ), cout );
}

void testing_map_gen_custom( IEngine& engine ) {
  SS ss;
  ClassicGameSetupParamsCustom const params{
    .land_mass   = e_land_mass::large,
    .land_form   = e_land_form::continents,
    .temperature = e_temperature::temperate,
    .climate     = e_climate::normal };
  fmt::println( "mode: {}", mode_name( params ) );
  generate_single_map_custom( engine, ss, params );
  print_ascii_map( ascii_map_formatter( ss ), cout );
}

void testing_map_gen_default( IEngine& engine ) {
  SS ss;
  fmt::println( "mode: new" );
  generate_single_map_new( engine, ss );
  print_ascii_map( ascii_map_formatter( ss ), cout );
}

void testing_map_gen_stats( IEngine& engine ) {
  base::e_log_level const old_level = base::global_log_level();
  set_global_log_level( base::e_log_level::error );
  SCOPE_EXIT { set_global_log_level( old_level ); };
  testing_map_gen_land_density_stats( engine );
  testing_map_gen_lake_stats( engine );
  testing_map_gen_biome_density_stats( engine );
  testing_map_gen_formation_stats( engine );
  testing_map_gen_river_stats( engine );
  testing_map_gen_native_stats( engine );
}

void drop_large_og_map( IEngine& engine ) {
  SS ss;
  generate_single_map_key( engine, ss,
                           /*reseed=*/true );
  size const sz = ss.terrain.world_size_tiles();
  sav::MapFile map_file;
  CHECK_HAS_VALUE( bridge::convert_map_to_og(
      ss.terrain.real_terrain().map, map_file ) );
  UNWRAP_CHECK_T( auto const home, base::user_home_folder() );
  string const filename =
      format( "{}/dev/revolution-now/LARGE.MP", home );
  CHECK_HAS_VALUE( sav::save_map_file( filename, map_file ) );
  print_ascii_map( ascii_map_formatter( ss ), cout );
  fmt::println( "saved OG map file of size {} to {}.", sz,
                filename );
}

} // namespace rn
