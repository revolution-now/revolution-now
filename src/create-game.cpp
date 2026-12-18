/****************************************************************
**create-game.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2025-12-20.
*
* Description: Handles the setup of a new game.
*
*****************************************************************/
#include "create-game.hpp"

// Revolution Now
#include "biomes.hpp"
#include "classic-sav.hpp"
#include "co-wait.hpp"
#include "harbor-units.hpp"
#include "irand.hpp"
#include "map-gen.hpp"
#include "new-game.hpp"
#include "perlin-map.hpp"
#include "player-mgr.hpp"
#include "terrain-mgr.hpp"
#include "unit-mgr.hpp"
#include "unit-ownership.hpp"

// NOTE: config inputs should be used judiciously here; the game
// key should specify anything that the user should be able to
// customize when creating a game.
// config
// TODO

// ss
#include "ss/nation.hpp"
#include "ss/ref.hpp"
#include "ss/root.hpp"
#include "ss/units.hpp"

// rds
#include "rds/switch-macro.hpp"

// luapp
#include "luapp/enum.hpp"

// gfx
#include "gfx/iter.hpp"

// rcl
#include "rcl/to.hpp"

// cdr
#include "cdr/ext-base.hpp"
#include "cdr/ext-builtin.hpp"
#include "cdr/ext-std.hpp"

// refl
#include "refl/to-str.hpp"

// base
#include "base/logger.hpp"
#include "base/timer.hpp"

namespace rn {

namespace {

using namespace std;

using ::base::ScopedTimer;
using ::base::valid;
using ::base::valid_or;
using ::gfx::matrix;
using ::gfx::point;
using ::gfx::rect;
using ::gfx::rect_iterator;
using ::gfx::size;
using ::refl::enum_values;

[[nodiscard]] bool has_bonuses( RealTerrain const& terrain ) {
  for( point const p : rect_iterator( terrain.map.rect() ) ) {
    MapSquare const& square = terrain.map[p];
    if( square.ground_resource.has_value() ) return true;
    if( square.forest_resource.has_value() ) return true;
    if( square.lost_city_rumor ) return true;
  }
  return false;
}

void convert_islands_to_mountains( RealTerrain& out ) {
  for( point const p : rect_iterator( out.map.rect() ) )
    if( is_island( as_const( out ), p ) )
      out.map[p].overlay = e_land_overlay::mountains;
}

valid_or<string> sanitize_land( GeneratedMapSetup const& setup,
                                RealTerrain& real_terrain ) {
  size const sz = real_terrain.map.size();
  // Hard buffer exclusion.
  auto const apply_exclusion = [&] {
    using enum e_surface;
    rect const land_zone = compute_land_zone( sz );
    lg.debug(
        "land exclusion margins: left={}, right={}, top={}, "
        "bottom={}.",
        land_zone.left(), sz.w - land_zone.right(),
        land_zone.top(), sz.h - land_zone.bottom() );
    auto& m = real_terrain.map;
    for( point const p : rect_iterator( m.rect() ) ) {
      if( p.is_inside( land_zone ) ) continue;
      if( setup.surface_generator.arctic.enabled ) {
        // The idea here is that on the arctic rows (if arctic is
        // enabled) we allow land on all tiles except for the
        // four corners of the map.
        if( p.y == 0 || p.y == sz.h - 1 )
          if( p.x > 0 && p.x < sz.w - 1 ) //
            continue;
      }
      m[p] = MapSquare{ .surface = water };
    }
  };

  // Apply this once since it could have the effect of creating
  // new islands which we then want to remove.
  apply_exclusion();

  // Sanitization.
  {
    auto const& surface_generator = setup.surface_generator;
    auto const& sanitization = surface_generator.sanitization;
    if( sanitization.remove_crosses )
      TIMED_CALL( remove_crosses, real_terrain );
    if( sanitization.remove_islands )
      TIMED_CALL( remove_islands, real_terrain );
  }

  // Shouldn't need to run this again, but we will anyway just to
  // eb safe since 1) we really don't want to violate it, and 2)
  // applying it just creates straight strips of water which
  // cannot create new xs and cannot (at this point) create new
  // islands since those would have already been created and re-
  // moved by the last iteration.
  apply_exclusion();

  // FIXME: it is possible that we might still end up with is-
  // lands here, and so we should probably do a pass later to put
  // mountains on them.
  return valid;
}

valid_or<string> generate_land_perlin(
    GeneratedMapSetup const& setup, MapMatrix& m ) {
  auto const& surface_generator = setup.surface_generator;

  auto const& perlin_settings =
      surface_generator.perlin_settings;
  matrix<PerlinGenTile> surface;

  auto const ok =
      TIMED_CALL( land_gen_perlin, perlin_settings,
                  surface_generator.target_density.fraction,
                  setup.size, surface );
  if( !ok ) return base::to_str( ok.error() );
  for( point const p : rect_iterator( surface.rect() ) )
    m[p].surface = surface[p].surface;

  return valid;
}

void generate_inland_lakes( GeneratedMapSetup const& setup,
                            IRand& rand, MapMatrix& m ) {
  size const sz                 = m.size();
  auto const& surface_generator = setup.surface_generator;
  // The constant scale applied ensures that at a normal land-
  // form (perlin scale = 12) we get the desired value and that
  // it scales properly with land form scale as in the way that
  // the OG does. Namely, if the scale increases beyond 12 then
  // the lake density appears to go down relatively speaking.
  //
  // This way, the player can leave the lake density at 1.0 and
  // by default it will do the right thing as the map scales
  // and the perlin scale changes. Then, if they make changes
  // to the lake density it will be more meaningful.
  double constexpr kNormalScale     = 12;
  double constexpr kContinentsScale = 15;
  // Density at scale 12 on normal map size with normal land
  // density as measured in the OG.
  double constexpr kD12 = .29;
  rand.reseed( setup.surface_generator.lakes.seed );
  double const land_form_scale = std::clamp(
      surface_generator.perlin_settings.land_form.scale,
      kNormalScale, kContinentsScale );
  // The 6*2^bias is so that the user config parameter ("bias")
  // can range from [-1,1] to cover the entire range of values
  // and with 0.0 being what reproduces OG behavior.
  int const need_lakes = lround(
      pow( 2.0, surface_generator.lakes.bias * 6.0 ) * //
      ( ( kD12 * kNormalScale ) / land_form_scale ) *  //
      sz.area() *                                      //
      pow( surface_generator.target_density.fraction, 2.5 ) );
  add_lakes( m, rand, need_lakes );
}

// Arctic. Should be done before exclusion/sanitization.
void elevate_arctic( GeneratedMapSetup const& setup, IRand& rand,
                     MapMatrix& m ) {
  if( !setup.surface_generator.arctic.enabled ) return;
  rand.reseed( setup.surface_generator.arctic.seed );
  double const actual_density = place_arctic(
      m, rand, setup.surface_generator.arctic.density.fraction );
  lg.debug( "arctic density: {:.3}%", actual_density * 100 );
}

valid_or<string> generate_map_native_impl(
    GeneratedMapSetup const& setup, RootState& root,
    RealTerrain& real_terrain, IRand& rand ) {
  auto& m = real_terrain.map;
  CHECK( setup.size.area() > 0, "map has zero tiles" );

  // Proto (off map) virtual tiles.
  generate_proto_tiles( root.zzz_terrain );

  // Elevation.
  GOOD_OR_RETURN(
      generate_land_perlin( setup, real_terrain.map ) );

  generate_inland_lakes( setup, rand, real_terrain.map );

  elevate_arctic( setup, rand, m );

  if( setup.surface_generator.clear_corridor.has_value() )
    create_ocean_corridor(
        *setup.surface_generator.clear_corridor,
        setup.surface_generator.arctic.enabled, m );

  GOOD_OR_RETURN( sanitize_land( setup, real_terrain ) );

  place_sea_lane( real_terrain.map );

  // Biomes. Note that the TerrainGenerator will handle the rng
  // seeding at each stage.
  TerrainGenerator terrain_gen( m, rand, setup );
  GOOD_OR_RETURN( terrain_gen.full() );

  return valid;
}

valid_or<string> generate_map_lua_impl(
    GeneratedMapSetup const& setup, lua::state& st ) {
  lua::table M = st["map_gen"].as<lua::table>();

  // Proto squares.
  // ------------------------------------------------------------
  M["generate_proto_squares"]();

  // Land generation.
  // ------------------------------------------------------------
  lua::table options = st.table.create();
  options["brush"]   = "mixed";
  options["land_density"] =
      setup.surface_generator.target_density.fraction;
  options["remove_crosses"] =
      ( setup.surface_generator.sanitization.remove_crosses );
  options["min_map_height_for_arctic"] = 10;

  options["arctic_tile_density"] =
      setup.surface_generator.arctic.density.fraction;

  // Assign land vs. water.
  M["generate_land"]( options );
  if( setup.surface_generator.arctic.enabled )
    M["create_arctic"](
        setup.surface_generator.arctic.density.fraction );
  M["assign_dry_ground_types"]();
  // We need to have already created the rivers before this.
  M["assign_wet_ground_types"]();
  // These need to be done before the rivers since rivers don't
  // seem to flow on hills/mountains in the OG.
  M["create_hills"]( options );
  M["create_mountains"]( options );
  M["create_rivers"]( options );
  M["forest_cover"]( options );
  M["distribute_bonuses"]();

  // Sea lane.
  // ------------------------------------------------------------
  M["create_sea_lanes"]();

  // Pacific Ocean.
  // ------------------------------------------------------------
  M["create_pacific_ocean"]();

  return valid;
}

valid_or<string> generate_map_native(
    GeneratedMapSetup const& setup, RootState& root,
    IRand& rand ) {
  CHECK( setup.size.area() > 0, "map has zero tiles" );

  auto modifier =
      [&]( RealTerrain& real_terrain ) -> valid_or<string> {
    GOOD_OR_RETURN( generate_map_native_impl(
        setup, root, real_terrain, rand ) );
    return valid;
  };

  valid_or<string> res = valid;
  root.zzz_terrain.modify_entire_map(
      [&]( RealTerrain& real_terrain ) {
        real_terrain.map = MapMatrix( setup.size );
        res              = modifier( real_terrain );
      } );

  int16_t const placement_seed =
      derive_placement_seed( setup.bonuses );
  root.zzz_terrain.set_placement_seed( placement_seed );

  // TODO: generate resources/LCRs using above placement seed.

  return res;
}

valid_or<string> generate_map_lua(
    GeneratedMapSetup const& setup, lua::state& st,
    TerrainState& terrain ) {
  CHECK( setup.size.area() > 0, "map has zero tiles" );

  auto modifier = [&]( RealTerrain& ) {
    return generate_map_lua_impl( setup, st );
  };

  valid_or<string> res = valid;
  terrain.modify_entire_map( [&]( RealTerrain& real_terrain ) {
    real_terrain.map = MapMatrix( setup.size );
    res              = modifier( real_terrain );
  } );
  return res;
}

valid_or<string> load_map_from_file(
    MapSource::load_from_file const& load_from_file,
    lua::state& lua, RootState& root ) {
  auto const load_terrain = [&]( RealTerrain&& src ) {
    root.zzz_terrain.modify_entire_map(
        [&]( RealTerrain& out ) { out = std::move( src ); } );
  };

  // Load the map.
  switch( load_from_file.type.epoch ) {
    case e_map_file_epoch::classic: {
      switch( load_from_file.type.format ) {
        case e_map_file_format::binary: {
          RealTerrain loaded;
          GOOD_OR_RETURN( load_classic_binary_map_file(
              load_from_file.path, loaded ) );
          load_terrain( std::move( loaded ) );
          break;
        }
        case e_map_file_format::json:
          return "classic json map format not yet "
                 "supported.";
        case e_map_file_format::rcl:
          return "classic rcl map format not yet supported.";
      }
      break;
    }
    case e_map_file_epoch::modern: {
      switch( load_from_file.type.format ) {
        case e_map_file_format::rcl:
          return "modern rcl map format not yet supported.";
        case e_map_file_format::binary:
          return "modern binary map format not yet "
                 "supported.";
        case e_map_file_format::json:
          return "modern json map format not yet supported.";
      }
      break;
    }
  }

  // Set proto tiles.
  generate_proto_tiles( root.zzz_terrain );

  if( load_from_file.convert_islands_to_mountains )
    root.zzz_terrain.modify_entire_map( [&]( RealTerrain& out ) {
      convert_islands_to_mountains( out );
    } );

  // Generate prime resources if needed.
  //
  // Depending on which map type we've loaded above, there may or
  // may not already be bonuses distributed there. For the
  // classic maps there will not be, and for the modern maps
  // there may be, though there may not be. So in either case we
  // will search the map to see if there are any bonuses and if
  // so we will leave them as they are, otherwise we will redis-
  // tribute them. Classic maps do not have prime resources and
  // LCRs builtin, thus we need to distribute them here.
  //
  // NOTE: we need to do this after mountainizing islands because
  // putting mountains on a tile affects which prime resource it
  // gets. Actually this is irrelevant in a sense because since
  // it has mountains on it, the tile will not be eligible as a
  // colony site and therefore no colony will be able to mine
  // that tile. That said, it will look incorrect if we e.g. put
  // a cotton resource on a mountain tile just from a visual
  // standpoint.
  if( !has_bonuses( root.zzz_terrain.real_terrain() ) &&
      load_from_file.bonuses.enabled ) {
    int16_t const placement_seed =
        derive_placement_seed( load_from_file.bonuses );
    auto const distribute_bonuses =
        lua["map_gen"]["distribute_bonuses"];
    distribute_bonuses( placement_seed );
  }

  return valid;
}

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
// NOTE: we visit each section in reverse order that it appears
// in the struct, since some of the earlier ones depend on the
// later ones.
valid_or<string> create_game_from_exchange_key(
    SS& ss, IMapUpdater& map_updater, IRand& rand,
    lua::state& lua, ExchangeKey const& key,
    ExchangeKeyGenerationMethod const& key_generation_method ) {
  RootState& root = ss.root;

  root = {}; // Just in case.

#if 0
  lg.info( "creating game from:\n{}", rcl::to_rcl( key ) );
#endif

  // MetaState state.
  // ------------------------------------------------------------
  root.meta.creation_strategy = CreationStrategy::exchange_key{
    .key = key, .generation_method = key_generation_method };

  // SettingsState state.
  // ------------------------------------------------------------
  lg.info( "create game: setting settings state..." );
  create_settings_state( key.settings, root.settings );

  // Rules.
  // ------------------------------------------------------------
  lg.info( "create game: setting rules..." );
  root.settings.game_setup_options.customized_rules =
      key.settings.rules;

  // Map.
  // ------------------------------------------------------------
  lg.info( "create game: generating map..." );
  bool const is_loaded_map =
      key.map.source.holds<MapSource::load_from_file>();
  SWITCH( key.map.source ) {
    CASE( load_from_file ) {
      GOOD_OR_RETURN(
          load_map_from_file( load_from_file, lua, root ) );
      break;
    }
    CASE( generate_native ) {
      ScopedTimer const timer( "total terrain generation time" );
      GOOD_OR_RETURN( generate_map_native( generate_native.setup,
                                           root, rand ) );
      break;
    }
    CASE( generate_lua ) {
      ScopedTimer const timer( "total terrain generation time" );
      GOOD_OR_RETURN(
          generate_map_lua( generate_lua.setup, lua,
                            ss.mutable_terrain_use_with_care ) );
      break;
    }
  }

  size const sz = root.zzz_terrain.real_terrain().map.size();
  auto const& m = root.zzz_terrain.real_terrain().map;

  // We need to do as the OG does and clear one column of ocean
  // (sea lane) on the right and left edges of the map. This is
  // important so that we don't run into trouble when selecting
  // the starting tiles for ships.
  //
  // NOTE: this is done both for loaded maps and generated maps,
  // even if that means overwriting land, hence why we are doing
  // it at this location. The generated maps shouldn't have land
  // in those columns, but we should clear them anyway just to be
  // safe.
  root.zzz_terrain.modify_entire_map( [&]( RealTerrain& out ) {
    enforce_left_right_sea_lane( out.map );
  } );

  // Nations/Players.
  // ------------------------------------------------------------
  lg.info( "create game: generating nations..." );
  rand.reseed( key.nations.seed );

  int const num_enabled_nations = [&] {
    int res = 0;
    for( auto const& [nation, setup] : key.nations.nations )
      if( setup.has_value() ) //
        ++res;
    return res;
  }();

  auto const starting_rows =
      compute_starting_rows( sz.h, num_enabled_nations );
  if( !starting_rows.has_value() )
    return "failed to compute unit starting rows";
  auto const assigned_rows = assign_starting_rows(
      key.nations, is_loaded_map, *starting_rows, rand );
  if( !assigned_rows.has_value() )
    return "failed to assign starting rows";

  for( e_nation const nation : enum_values<e_nation> ) {
    if( !key.nations.nations[nation].has_value() ) continue;
    auto const& setup          = *key.nations.nations[nation];
    e_player const player_type = colonial_player_for( nation );
    Player& player    = add_new_player( ss, player_type );
    player.name       = setup.name;
    player.control    = setup.control;
    player.money      = setup.money.value;
    int const row     = ( *assigned_rows )[nation];
    auto const column = compute_starting_column( m, row );
    if( !column.has_value() )
      return format(
          "failed to find starting point for nation {}",
          nation );
    point const starting_point{ .x = *column, .y = row };
    StartingUnits const& starting_unit = setup.starting_units;
    // NOTE: in the OG, the ships are not actually created on the
    // map; they are created on the high seas setting sail for
    // the new world, such that on their first turn they will be
    // on the map. So the initial ship position should simply be
    // used to initialize the player.sailed_from field so that
    // the ships will be placed where we want them. This is a
    // nice way to solve the problem that we can't run the inter-
    // active methods here if we were to place units on the map
    // directly, which might break some invariants like the unit
    // could be placed next to land but not have discovered the
    // new world. This prevents that because the unit won't move
    // onto the map until the game begins. Also, we don't need
    // the map updater here which we would need if we were
    // placing units on the map.
    UnitId const ship_id =
        create_unit_in_harbor( ss, player, starting_unit.ship );
    unit_sail_to_new_world( ss, ship_id );
    // Set the starting point so that when we land in the new
    // world we will attempt to go to that tile. There is a slim
    // chance (on small maps) that another nation could have
    // moved into that tile, but that's ok, another nearby tile
    // will be selected if that happens (using the same mechanism
    // that applies whenever a ship normally returns from the
    // harbor).
    UNWRAP_CHECK_T(
        auto& harbor_view_state,
        root.units.maybe_harbor_view_state_of( ship_id ) );
    harbor_view_state.sailed_from = starting_point;
    UnitId const colonist_id      = create_free_unit(
        root.units, player, starting_unit.colonist );
    UnitId const military_id = create_free_unit(
        root.units, player, starting_unit.military );
    // NOTE: this will check-fail if we fail to insert the units
    // into the cargo, but that should have been checked already
    // in the relevant exchange key validation method.
    UnitOwnershipChanger( ss, colonist_id )
        .change_to_cargo( ship_id, /*starting_slot=*/0 );
    UnitOwnershipChanger( ss, military_id )
        .change_to_cargo( ship_id, /*starting_slot=*/0 );
    while( advance_unit_on_high_seas( ss, player, ship_id ) !=
           e_high_seas_result::arrived_in_new_world );
#if 0
    create_old_world_state( player )
    create_revolution_state( ROOT.settings, player )
    init_prices( options )
#endif
  }

#if 0
  // Natives.
  // ------------------------------------------------------------
  lg.info( "create game: generating natives..." );
  lua::table natives_options            = lua.table.create();
  natives_options["dwelling_frequency"] = 0.14; // TODO
  lua::table native_tribes = lua::table::create_or_get(
      natives_options["native_tribes"] );
  for( int i = 1; auto const& [tribe_type, tribe_setup] :
                  setup.natives.tribes ) {
    if( !tribe_setup.has_value() ) continue;
    native_tribes[i++] = tribe_type;
  }
  natives_options["native_tribes"] = native_tribes;
  lua["map_gen"]["create_indian_villages"]( natives_options );
#endif

#if 0
  // Create turn state.
  // ------------------------------------------------------------
  lg.info( "create game: generating turn state..." );
  ss.turn.time_point.year = setup.settings.starting_year;
  ss.turn.time_point.season =setup.settings.starting_season;

  // Map view state.
  // ------------------------------------------------------------
  lg.info( "create game: generating map view state..." );
  lua["new_game"]["create_mapview_state"]( player_options );
#endif

  // FIXME: temporary
  root.land_view.viewport.zoom        = 1.0;
  root.settings.cheat_options.enabled = true;
  root.land_view.viewport.zoom        = 0.01;
  root.land_view.map_revealed.emplace<MapRevealed::entire>();

  return valid;
}

} // namespace rn
