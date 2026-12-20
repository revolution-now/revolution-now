/****************************************************************
**new-game.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-16.
*
* Description: Helpers for constructing the non-map game state
*              when creating a new game.
*
*****************************************************************/
#include "new-game.hpp"

// Revolution Now
#include "harbor-units.hpp"
#include "immigration.hpp"
#include "irand.hpp"
#include "price-group.hpp"
#include "unit-mgr.hpp"
#include "unit-ownership.hpp"

// NOTE: config inputs should be used judiciously here; the game
// key should specify anything that the user should be able to
// customize when creating a game.
// config
#include "config/cheat.rds.hpp"
#include "config/market.rds.hpp"
#include "config/revolution.rds.hpp"
#include "config/rn.rds.hpp"

// ss
#include "ss/key.rds.hpp"
#include "ss/land-view.rds.hpp"
#include "ss/map-matrix.hpp"
#include "ss/nation.hpp"
#include "ss/old-world-state.rds.hpp"
#include "ss/player.rds.hpp"
#include "ss/players.rds.hpp"
#include "ss/ref.hpp"
#include "ss/settings.rds.hpp"
#include "ss/units.hpp"

// C++ standard library
#include <numeric>
#include <ranges>

namespace rg = ::std::ranges;
namespace rv = ::std::ranges::views;

namespace rn {

namespace {

using namespace std;

using ::base::maybe;
using ::base::nothing;
using ::gfx::point;
using ::gfx::size;
using ::refl::enum_map;
using ::refl::enum_values;
using ::rv::iota;

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
// The idea here is that we take the height of the map and divide
// it into N+1 chunks, where N is the number of nations that are
// enabled in this game. It is important to choose N in that way
// because, let's say in the future we wanted to double the
// number of available nations in the game (e_nation); we'd still
// want the case where the four traditional nations are the only
// ones enabled to reproduce the placement of the OG.
maybe<vector<int>> compute_starting_rows(
    int const map_h, int const num_enabled_nations ) {
  maybe<vector<int>> res;

  if( num_enabled_nations > map_h ) return res;

  auto const slot_to_row = [&]( int const slot ) {
    CHECK_GT( num_enabled_nations, 0 );
    double const jump = ( map_h - num_enabled_nations ) /
                        double( num_enabled_nations + 1 );
    // Need to add an extra `slot` because the jump is just the
    // space between markers; it doesn't include the one space
    // taken up by the marker.
    return int( floor( ( slot + 1 ) * jump + slot ) );
  };

  auto& rows = res.emplace();
  for( int const slot : iota( 0, num_enabled_nations ) )
    rows.push_back( slot_to_row( slot ) );

  return res;
}

maybe<enum_map<e_nation, int>> assign_starting_rows(
    NationsSetup const& setup, bool const is_loaded_map,
    vector<int> const& rows, IRand& rand ) {
  auto constexpr& kNations = enum_values<e_nation>;
  maybe<enum_map<e_nation, int>> res;

  auto const is_enabled = [&]( e_nation const nation ) {
    return setup.nations[nation].has_value();
  };

  auto const is_human = [&]( e_nation const nation ) {
    return is_enabled( nation ) &&
           setup.nations[nation]->control ==
               e_player_control::human;
  };

  int const n_enabled = rg::count_if( kNations, is_enabled );
  int const n_humans  = rg::count_if( kNations, is_human );
  CHECK_LE( n_humans, n_enabled );
  CHECK_GE( n_enabled, 0 );
  CHECK_EQ( ssize( rows ), n_enabled );

  auto const is_valid_human_slot = [&]( int const slot ) {
    // If there are no nations enabled then there are no slots,
    // so we shouldn't even be here.
    CHECK_GT( n_enabled, 0 );
    CHECK_GE( slot, 0 );
    CHECK_LT( slot, n_enabled );
    if( is_loaded_map )
      // The OG allows the human player to by in any slot (ran-
      // domly chosen) when the map is loaded. Originally that
      // would have meant "the america map", but after the map
      // editor was made available, the same flag would have ap-
      // plied to the map editor maps.
      return true;
    if( n_humans != 1 )
      // In this case we have a non-traditional game, and so the
      // usual rules don't really have to apply. In fact, we may
      // have more human players than there are slots tradition-
      // ally available to humans, e.g. if all players are human.
      // This is important because if there are multiple human
      // players then there may anyway not even be enough "middle
      // spots" for them, so we have to relax that rule. The ex-
      // treme case would be if all nations were human.
      return true;
    auto const mid  = n_enabled / 2;
    auto const up   = std::max( mid - 1, 0 );
    auto const down = std::min( mid + 1, n_enabled - 1 );
    // In a traditional game there are always four enabled na-
    // tions, so there are four slots chosen along the map edge.
    // The OG puts the (single) human player in one of the two
    // middle slots, so we reproduce that whenever there are an
    // even number of nations enabled. If there are an odd number
    // then we use the middle three slots.
    if( n_enabled % 2 == 0 )
      return slot == mid || slot == up;
    else
      return slot == up || slot == mid || slot == down;
  };

  struct SlottedRow {
    int slot = {};
    int row  = {};
  };
  vector<SlottedRow> slots;
  slots.reserve( rows.size() );
  for( int slot = 0; int const row : rows )
    slots.push_back( { .slot = slot++, .row = row } );

  rand.shuffle( slots );
  // Human-eligible slots/rows on the right.
  rg::stable_partition( slots, [&]( SlottedRow const& srow ) {
    return !is_valid_human_slot( srow.slot );
  } );

  auto& assigned = res.emplace();

  // Humans first so that the non-humans don't use up all the
  // human slots, since non-humans can occupy either.
  for( e_nation const nation : kNations ) {
    if( !is_enabled( nation ) ) continue;
    if( !is_human( nation ) ) continue;
    CHECK( !slots.empty() );
    // NOTE: if we have multiple humans then is_valid_human_slot
    // will always return true, so we don't have to worry about
    // running out of valid human slots here. In the case that we
    // have a single human then it will be fine because there is
    // always at least one human slot.
    CHECK( is_valid_human_slot( slots.back().slot ) );
    assigned[nation] = slots.back().row;
    slots.pop_back();
  }
  CHECK_EQ( ssize( slots ), n_enabled - n_humans );

  // Non-humans.
  for( e_nation const nation : kNations ) {
    if( !is_enabled( nation ) ) continue;
    if( is_human( nation ) ) continue;
    CHECK( !slots.empty() );
    assigned[nation] = slots.back().row;
    slots.pop_back();
  }
  CHECK( slots.empty() );

  return assigned;
}

maybe<int> compute_starting_column( MapMatrix const& m,
                                    int const row ) {
  size const sz = m.size();
  CHECK_LT( row, sz.h );
  int const w = sz.w;
  CHECK_GT( w, 0 );
  auto const is_land = [&]( int const x ) {
    point const p{ .x = x, .y = row };
    MapSquare const& square = m[p];
    return square.surface == e_surface::land;
  };
  auto const is_sea_lane = [&]( int const x ) {
    if( is_land( x ) ) return false;
    point const p{ .x = x, .y = row };
    MapSquare const& square = m[p];
    return square.sea_lane;
  };
  int x = w - 1;
  for( ; x >= 0; --x ) {
    if( is_land( x ) ) break;
    if( is_sea_lane( x ) ) //
      break;
  }
  if( x < 0 || !is_sea_lane( x ) )
    // Can't find a sea lane tile walking from the right edge of
    // the map.
    return nothing;
  // Found first sea lane. Now find the left edge of it.
  for( ; x >= 0; --x )
    if( !is_sea_lane( x ) ) //
      break;
  ++x;
  CHECK_GE( x, 0 );
  CHECK_LT( x, w );
  CHECK( is_sea_lane( x ) );
  return x;
}

void create_settings_state( GameSettingsSetup const& setup,
                            SettingsState& settings ) {
  settings.game_setup_options.difficulty = setup.difficulty;
  settings.cheat_options.enabled =
      config_cheat.enable_cheat_mode_by_default;
  settings.colony_options.numbers              = false;
  settings.game_setup_options.customized_rules = setup.rules;
  auto const& menu_opts = config_rn.game_menu_options_defaults;
  for( auto const& [k, v] : menu_opts )
    settings.in_game_options.game_menu_options[k] = v;
  if( setup.difficulty == e_difficulty::discoverer )
    settings.in_game_options
        .game_menu_options[e_game_menu_option::tutorial_hints] =
        true;
}

expect<point> create_starting_units(
    SS& ss, Player& player, e_nation const nation,
    StartingUnits const& starting_units, MapMatrix const& m,
    int const row ) {
  auto const column = compute_starting_column( m, row );
  if( !column.has_value() )
    return format( "failed to find starting point for nation {}",
                   nation );
  point const starting_point{ .x = *column, .y = row };
  // NOTE: in the OG, the ships are not actually created on the
  // map; they are created on the high seas setting sail for the
  // new world, such that on their first turn they will be on the
  // map. So the initial ship position should simply be used to
  // initialize the player.sailed_from field so that the ships
  // will be placed where we want them. This is a nice way to
  // solve the problem that we can't run the interactive methods
  // here if we were to place units on the map directly, which
  // might break some invariants like the unit could be placed
  // next to land but not have discovered the new world. This
  // prevents that because the unit won't move onto the map until
  // the game begins. Also, we don't need the map updater here
  // which we would need if we were placing units on the map.
  UnitId const ship_id =
      create_unit_in_harbor( ss, player, starting_units.ship );
  unit_sail_to_new_world( ss, ship_id );
  // Set the starting point so that when we land in the new world
  // we will attempt to go to that tile. There is a slim chance
  // (on small maps) that another nation could have moved into
  // that tile, but that's ok, another nearby tile will be se-
  // lected if that happens (using the same mechanism that ap-
  // plies whenever a ship normally returns from the harbor).
  UNWRAP_CHECK_T(
      auto& harbor_view_state,
      ss.units.maybe_harbor_view_state_of( ship_id ) );
  harbor_view_state.sailed_from = starting_point;
  UnitId const colonist_id      = create_free_unit(
      ss.units, player, starting_units.colonist );
  UnitId const military_id = create_free_unit(
      ss.units, player, starting_units.military );
  // NOTE: this will check-fail if we fail to insert the units
  // into the cargo, but that should have been checked already in
  // the relevant exchange key validation method.
  UnitOwnershipChanger( ss, colonist_id )
      .change_to_cargo( ship_id, /*starting_slot=*/0 );
  UnitOwnershipChanger( ss, military_id )
      .change_to_cargo( ship_id, /*starting_slot=*/0 );
  while( advance_unit_on_high_seas( ss, player, ship_id ) !=
         e_high_seas_result::arrived_in_new_world );
  return starting_point;
}

void create_landview_state(
    NationsSetup const& nations,
    enum_map<e_nation, point> const& starting_points,
    LandViewState& land_view_state ) {
  land_view_state.viewport.zoom = 1.0;
  for( auto const& [nation, nation_setup] : nations.nations ) {
    if( !nation_setup.has_value() ) continue;
    point const start                 = starting_points[nation];
    land_view_state.viewport.center_x = start.x * 32 + 16;
    land_view_state.viewport.center_y = start.y * 32 + 16;
  }
}

void create_revolution_state( e_difficulty const difficulty,
                              Player& player ) {
  // Expeditionary force.
  player.revolution.expeditionary_force =
      config_revolution.ref_forces.initial_forces[difficulty];
}

void create_old_world_state( SettingsState const& settings,
                             IRand& rand, Player& player,
                             OldWorldState& old_world ) {
  // Immigrants state.
  for( e_unit_type& unit_type :
       old_world.immigration.immigrants_pool )
    unit_type =
        pick_next_unit_for_pool( rand, player, settings );

  // Tax rate.
  old_world.taxes.tax_rate = 0;
}

// This needs to be done for all players together, since all of
// their markets should start out with the same (random) prices.
void init_market_prices( PlayersState& players, IRand& rand ) {
  // First non-processed goods, then processed goods.

  // Initializes the same commodity for all players to the same
  // value.
  auto const init_commodity = [&]( e_commodity const comm ) {
    int const min = config_market.price_behavior[comm]
                        .price_limits.bid_price_start_min;
    int const max = config_market.price_behavior[comm]
                        .price_limits.bid_price_start_max;
    CHECK_LE( min, max );
    int const bid_price = rand.uniform_int( min, max );
    for( auto const& [player_type, player] : players.players ) {
      if( !player.has_value() ) continue;
      e_nation const nation = nation_for( player_type );
      players.old_world[nation]
          .market.commodities[comm]
          .bid_price = bid_price;
    }
  };

  {
    using enum e_commodity;
    init_commodity( food );
    init_commodity( sugar );
    init_commodity( tobacco );
    init_commodity( cotton );
    init_commodity( furs );
    init_commodity( lumber );
    init_commodity( ore );
    init_commodity( silver );
    init_commodity( horses );
    // Skip processed goods, those are done below.
    init_commodity( trade_goods );
    init_commodity( tools );
    init_commodity( muskets );
  }

  // Now the processed goods.

  // This will create a price group object which will randomly
  // initialize the starting volumes in the correct way and allow
  // us to get the initial prices. Then we assign those same
  // prices to all players.
  ProcessedGoodsPriceGroupConfig config =
      default_processed_goods_price_group_config();
  auto const& model_params = config_market.processed_goods_model;
  for( e_processed_good const good :
       enum_values<e_processed_good> )
    config.starting_intrinsic_volumes[good] =
        generate_random_intrinsic_volume(
            rand, model_params.random_init_center,
            model_params.random_init_window );
  ProcessedGoodsPriceGroup const group( config );
  enum_map<e_processed_good, int> const eq_ask_prices =
      group.equilibrium_prices();
  for( e_processed_good const good :
       enum_values<e_processed_good> ) {
    e_commodity const comm = to_commodity( good );
    for( auto const& [player_type, player] : players.players ) {
      if( !player.has_value() ) continue;
      e_nation const nation = nation_for( player_type );
      auto& old_world       = players.old_world[nation];
      PlayerMarketItem& item =
          old_world.market.commodities[comm];
      int const spread      = config_market.price_behavior[comm]
                                  .price_limits.bid_ask_spread;
      item.bid_price        = eq_ask_prices[good] - spread;
      item.intrinsic_volume = 0; // not used.
    }
    players.global_market_state.commodities[comm]
        .intrinsic_volume = group.intrinsic_volume( good );
  }
}

} // namespace rn
