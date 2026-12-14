/****************************************************************
**game-setup.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2025-12-20.
*
* Description: Creates UI sequences used to game-setup the game.
*
*****************************************************************/
#include "game-setup.hpp"

// Revolution Now
#include "co-wait.hpp"
#include "difficulty-screen.hpp"
#include "game-setup.rds.hpp"
#include "iengine.hpp"
#include "igui.hpp"
#include "irand.hpp"
#include "perlin-map.hpp"

// config
#include "config/map-gen.rds.hpp"
#include "config/nation.rds.hpp"
#include "config/options.rds.hpp"
#include "config/turn.rds.hpp"

// ss
#include "ss/key.hpp"
#include "ss/meta.rds.hpp"
#include "ss/rds-helpers.hpp"

// refl
#include "refl/query-enum.hpp"
#include "refl/traverse.hpp"
#include "refl/validate.hpp"

// traverse
#include "traverse/ext-base.hpp"
#include "traverse/ext-std.hpp"
#include "traverse/ext.hpp"
#include "traverse/recursive.hpp"

// base
#include "base/logger.hpp"
#include "base/meta.hpp"

namespace rn {

namespace {

using namespace std;

using ::base::valid;
using ::base::valid_or;
using ::gfx::size;
using ::refl::enum_map;
using ::refl::enum_values;

// NOTE: non-portable rng methods are allowed in this module be-
// cause we are only generating the exchange key. When that ex-
// change key is later evaluated to generate the map then they
// are not allowed.
[[nodiscard]] double NONPORTABLE__sample_normal(
    IRand& rand, BoundedNormalDist const& params ) {
  return clamp(
      rand.NONPORTABLE__normal( params.mean, params.stddev ),
      params.min, params.max );
}

[[nodiscard]] double sample_uniform(
    IRand& rand, UniformDist const& params ) {
  return rand.uniform_double( params.min, params.max );
}

wait<maybe<e_nation>> choose_human( IGui& gui ) {
  EnumChoiceConfig const config{
    .msg = "Select Your Nation:",
  };
  co_return co_await gui.optional_enum_choice<e_nation>(
      config );
}

// TODO: make this a transparent window, kind of like the OG.
wait<maybe<string>> choose_leader_name( IGui& gui,
                                        e_nation const nation ) {
  co_return co_await gui.optional_string_input(
      StringInputConfig{
        .msg          = "Please Enter Your Name:",
        .initial_text = config_nation.nations[nation]
                            .default_leader_name } );
}

struct Reseeder : public trv::RecursiveTraverserWithTracking {
  Reseeder( IRand& rand ) : rand_( rand ) {}

  [[maybe_unused]] void visit( rng::seed& e ) {
    e = rand_.new_deterministic_seed();
    lg.debug( "reseeding: {} with {}", path(), e );
  }

  [[maybe_unused]] void visit( auto const& ) {}

  IRand& rand_;
};

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
int compute_corridor_rows( int const map_h ) {
  auto const& conf = config_map_gen.terrain_generation
                         .land_layout.ocean_corridor;
  if( map_h < conf.min_map_height.value ) return 0;
  double const clearing_level    = conf.clearing_level.value;
  double const clearing_rows_min = conf.clearing_rows_min.value;
  int const rows = static_cast<int>( round( std::max(
      ( map_h / 35.0 ) * clearing_level, clearing_rows_min ) ) );
  return rows;
}

ExchangeKey create_classic_game_key(
    IRand& rand,
    ClassicGameSetupParamsEvaluated const& params ) {
  ExchangeKey key;

  // category: settings_state
  // ------------------------------------------------------------
  key.settings.difficulty = params.common.difficulty;

  // category: rules
  // ------------------------------------------------------------
  key.settings.rules = config_options.default_values;

  // category: map
  // ------------------------------------------------------------
  size const sz = config_map_gen.default_map_size;

  auto const& map_conf = config_map_gen.terrain_generation;

  rng::PerlinSeed const perlin_seed =
      generate_perlin_seed( rand.new_deterministic_seed() );

  PerlinMapSettings const perlin_settings{
    .land_form = params.land_form,
    .edge_suppression =
        map_conf.land_layout.land_form.perlin_edge_suppression,
    .seed = perlin_seed,
  };

  SurfaceSanitizationSetup const surface_sanitization{
    .remove_crosses = map_conf.land_layout.remove_crosses,
    .remove_islands = true,
  };

  LakesSetup const lakes_setup{
    .seed = rand.new_deterministic_seed(),
    .bias = sample_uniform(
        rand, map_conf.land_layout.inland_lakes.bias ),
  };

  auto const clear_corridor = [&] {
    maybe<CorridorClearingSetup> res;
    auto const& conf = map_conf.land_layout.ocean_corridor;
    int const rows   = compute_corridor_rows( sz.h );
    switch( conf.mode ) {
      using enum config::map_gen::e_corridor_mode;
      case none:
        break;
      case north: {
        auto& o                  = res.emplace();
        o.location               = e_corridor_location::north;
        o.rows.value             = rows;
        o.suppress_on_path_found = conf.suppress_on_path_found;
        break;
      }
      case south: {
        auto& o                  = res.emplace();
        o.location               = e_corridor_location::south;
        o.rows.value             = rows;
        o.suppress_on_path_found = conf.suppress_on_path_found;
        break;
      }
      case random: {
        auto& o         = res.emplace();
        auto const& arr = enum_values<e_corridor_location>;
        o.location      = rand.pick_one( arr );
        o.rows.value    = rows;
        o.suppress_on_path_found = conf.suppress_on_path_found;
        break;
      }
    }
    return res;
  }();

  SurfaceGeneratorSetup const surface_generator{
    .target_density  = { .fraction = params.land_density },
    .perlin_settings = perlin_settings,
    .lakes           = lakes_setup,
    .arctic{
      .seed = rand.new_deterministic_seed(),
      .enabled =
          map_conf.land_layout.arctic.enabled &&
          sz.h >= map_conf.land_layout.arctic.min_map_height,
      .density =
          DoublePercent{
            .fraction =
                map_conf.land_layout.arctic.density.fraction },
    },
    .clear_corridor = clear_corridor,
    .sanitization   = surface_sanitization,
  };

  WeatherSetup const weather{
    .temperature = params.temperature,
    .climate     = params.climate,
  };

  RiverSetup const rivers{
    .seed       = rand.new_deterministic_seed(),
    .parameters = map_conf.rivers,
  };

  BiomesSetup const biomes{
    .seed       = rand.new_deterministic_seed(),
    .parameters = map_conf.biomes,
  };

  BonusesSetup const bonuses{
    .seed    = rand.new_deterministic_seed(),
    .enabled = true,
  };

  ElevationSetup const elevation{
    .seed       = rand.new_deterministic_seed(),
    .parameters = map_conf.land_layout.elevation,
  };

  GeneratedMapSetup const generated_map_setup{
    .size              = sz,
    .surface_generator = surface_generator,
    .elevation         = elevation,
    .weather           = weather,
    .rivers            = rivers,
    .biomes            = biomes,
    .bonuses           = bonuses,
  };

  key.map = MapSetup{ .source = MapSource::generate_native{
                        .setup = generated_map_setup } };

  // category: natives
  // ------------------------------------------------------------
  for( e_tribe const tribe_type : enum_values<e_tribe> ) {
    auto& tribe_setup = key.natives.tribes[tribe_type].emplace();
    // TODO
    (void)tribe_setup;
  }

  // category: nations
  // ------------------------------------------------------------
  e_nation const human_nation = params.common.player;
  for( e_nation const nation : enum_values<e_nation> ) {
    using enum e_player_control;
    auto& o   = key.nations.nations[nation].emplace();
    o.control = ( human_nation == nation ) ? human : ai;
    o.name = config_nation.nations[nation].default_leader_name;
    if( o.control == human ) o.name = params.common.player_name;
  }

  // category: turns
  // ------------------------------------------------------------
  key.settings.starting_year =
      config_turn.game_start.starting_year;
  key.settings.starting_season =
      config_turn.game_start.starting_season;

  // category: gameplay seed.
  // ------------------------------------------------------------
  // A random device will be used to init the generator when this
  // game begins.
  key.gameplay_seed = nothing;

  return key;
}

ExchangeKey create_default_game_key(
    IRand& rand, ClassicGameSetupParamsCommon const& common ) {
  auto const& map_conf = config_map_gen.terrain_generation;
  // These lists must be non-empty or check-fail, but that should
  // have been validated during config validation.
  auto const land_form = rand.pick_one(
      map_conf.land_layout.land_form.fully_random );
  auto const land_mass = rand.pick_one(
      map_conf.land_layout.land_mass.fully_random );
  auto const temperature =
      rand.pick_one( map_conf.weather.temperature.fully_random );
  auto const climate =
      rand.pick_one( map_conf.weather.climate.fully_random );

  rng::PerlinLandForm const perlin_land_form{
    .scale = NONPORTABLE__sample_normal(
        rand,
        map_conf.land_layout.land_form.customized[land_form]
            .scale ),
    .fractal =
        map_conf.land_layout.land_form.customized[land_form]
            .fractal };

  ClassicGameSetupParamsEvaluated const params{
    .common       = common,
    .land_density = NONPORTABLE__sample_normal(
        rand,
        map_conf.land_layout.land_mass.customized[land_mass] ),
    .land_form = perlin_land_form,
    .temperature =
        map_conf.weather.temperature.customized[temperature],
    .climate = map_conf.weather.climate.customized[climate],
  };
  return create_classic_game_key( rand, params );
}

ExchangeKey create_classic_customized_game_key(
    IRand& rand, ClassicGameSetupParams const& params ) {
  auto const& map_conf      = config_map_gen.terrain_generation;
  double const land_density = NONPORTABLE__sample_normal(
      rand, map_conf.land_layout.land_mass
                .customized[params.custom.land_mass] );
  rng::PerlinLandForm const perlin_land_form{
    .scale = NONPORTABLE__sample_normal(
        rand, map_conf.land_layout.land_form
                  .customized[params.custom.land_form]
                  .scale ),
    .fractal = map_conf.land_layout.land_form
                   .customized[params.custom.land_form]
                   .fractal };

  ClassicGameSetupParamsEvaluated const evaluated{
    .common       = params.common,
    .land_density = land_density,
    .land_form    = perlin_land_form,
    .temperature =
        config_map_gen.terrain_generation.weather.temperature
            .customized[params.custom.temperature],
    .climate = config_map_gen.terrain_generation.weather.climate
                   .customized[params.custom.climate],
  };

  return create_classic_game_key( rand, evaluated );
}

ExchangeKey create_america_game_key(
    IRand& rand, ClassicGameSetupParamsCommon const& common ) {
  ExchangeKey setup = create_default_game_key( rand, common );

  setup.map = MapSetup{
    .source =
        MapSource::load_from_file{
          // TODO: get this via a file selection dialog, and then
          // potentially cache it in the user settings.
          .path = "test/data/saves/classic/map/AMER2.MP",
          .type = { .epoch    = e_map_file_epoch::classic,
                    .format   = e_map_file_format::binary,
                    .contents = e_map_file_contents::map_only },
          // The OG seems hard-coded to detect when a file named
          // AMER2.MP is loaded and it will place a mountain on
          // all of the islands on the map (there appear to be
          // three of them), likely to prevent founding a colony
          // there which would allow cheating in a sense.
          .convert_islands_to_mountains = true,
          .bonuses =
              BonusesSetup{
                .seed = rand.new_deterministic_seed() } },
  };

  // TODO: see if we need to override any settings related to the
  // natives, such as dwelling frequency.
  return setup;
}

wait<maybe<ClassicGameSetupParamsCommon>>
create_classic_game_common_params( IEngine& engine,
                                   Planes& planes, IGui& gui ) {
  auto const difficulty =
      co_await choose_difficulty_screen( engine, planes );
  if( !difficulty.has_value() ) co_return nothing;

  auto const nation = co_await choose_human( gui );
  if( !nation.has_value() ) co_return nothing;

  auto const human_name =
      co_await choose_leader_name( gui, *nation );
  if( !human_name.has_value() ) co_return nothing;

  co_return ClassicGameSetupParamsCommon{
    .difficulty  = *difficulty,
    .player      = *nation,
    .player_name = *human_name };
}

wait<maybe<ClassicGameSetupParamsCustom>>
create_classic_game_custom_params( IEngine&, Planes&,
                                   IGui& gui ) {
  ClassicGameSetupParamsCustom params;
  {
    EnumChoiceConfig const config{
      .msg = "Select Land Mass:",
    };
    UNWRAP_CO_RETURN(
        params.land_mass,
        co_await gui.optional_enum_choice<e_land_mass>(
            config, e_land_mass::moderate ) );
  }
  {
    EnumChoiceConfig const config{
      .msg = "Select Land Form:",
    };
    UNWRAP_CO_RETURN(
        params.land_form,
        co_await gui.optional_enum_choice<e_land_form>(
            config, e_land_form::normal ) );
  }
  {
    EnumChoiceConfig const config{
      .msg = "Select Temperature:",
    };
    UNWRAP_CO_RETURN(
        params.temperature,
        co_await gui.optional_enum_choice<e_temperature>(
            config, e_temperature::temperate ) );
  }
  {
    EnumChoiceConfig const config{
      .msg = "Select Climate:",
    };
    UNWRAP_CO_RETURN(
        params.climate,
        co_await gui.optional_enum_choice<e_climate>(
            config, e_climate::normal ) );
  }
  co_return params;
}

wait<maybe<ExchangeKey>> create_customized_game_key(
    IEngine& engine, Planes& planes, IGui& gui,
    e_customization_mode const mode,
    ExchangeKeyGenerationMethod& method ) {
  switch( mode ) {
    using enum e_customization_mode;
    case classic: {
      ClassicGameSetupParams params;
      UNWRAP_CO_RETURN(
          params.custom,
          co_await create_classic_game_custom_params(
              engine, planes, gui ) );
      method
          .emplace<ExchangeKeyGenerationMethod::
                       customize_game_classic>()
          .params = params.custom;
      UNWRAP_CO_RETURN(
          params.common,
          co_await create_classic_game_common_params(
              engine, planes, gui ) );
      co_return create_classic_customized_game_key(
          engine.rand(), params );
    }
    case modern: {
      // TODO
      NOT_IMPLEMENTED;
      // break;
    }
    case extreme: {
      // TODO
      NOT_IMPLEMENTED;
      // break;
    }
  }
  co_return nothing;
}

/****************************************************************
** Validation.
*****************************************************************/
valid_or<string> ClassicGameSetupParamsEvaluated::validate()
    const {
  REFL_VALIDATE( land_density > 0.0 && land_density <= 1.0,
                 "land_density must be in the range (0, 1.0]." );
  return valid;
}

valid_or<string> validate_game_key( ExchangeKey const& setup ) {
  return refl::validate_recursive( setup );
}

void randomize_game_key_seeds( IRand& rand,
                               ExchangeKey& setup ) {
  // We could just use the simpler `traverse_recursive` here, but
  // using the object allows us to log the paths as we go.
  Reseeder reseeder( rand );
  reseeder( setup );

  // The perlin seed is a non-standard one so it won't be covered
  // by the operation above; must do it manually.
  auto const perlin_entropy = rand.new_deterministic_seed();
  lg.debug( "reseeding: (perlin) with {}", perlin_entropy );
  UNWRAP_CHECK_T(
      auto& generate_native,
      setup.map.source.get_if<MapSource::generate_native>() );
  auto& native = generate_native.setup;
  native.surface_generator.perlin_settings.seed =
      generate_perlin_seed( perlin_entropy );
}

} // namespace rn
