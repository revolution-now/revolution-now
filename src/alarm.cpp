/****************************************************************
**alarm.cpp
*
* Project: Revolution Now
*
* Created by dsicilia on 2022-11-07.
*
* Description: Things related to alarm level of tribes and
*              dwellings.
*
*****************************************************************/
#include "alarm.hpp"

// Revolution Now
#include "map-square.hpp"
#include "native-owned.hpp"

// config
#include "config/natives.rds.hpp"

// ss
#include "ss/dwelling.rds.hpp"
#include "ss/natives.hpp"
#include "ss/player.rds.hpp"
#include "ss/ref.hpp"
#include "ss/terrain.hpp"
#include "ss/tribe.rds.hpp"

// C++ standard library
#include <cmath>

using namespace std;

namespace rn {

namespace {

[[nodiscard]] int clamp_tribal_alarm( int alarm ) {
  return clamp( alarm, 0, 100 );
}

[[nodiscard]] int clamp_round_tribal_alarm( double alarm ) {
  return clamp_tribal_alarm( lround( floor( alarm ) ) );
}

[[nodiscard]] double scale_alarm_delta_for_pocahontas(
    double delta ) {
  // Pocahontas never slows an alarm change when it is in the
  // player's favor; only when anger is increasing.
  if( delta < 0 ) return delta;
  return delta *
         config_natives.alarm
             .tribal_alarm_increase_scale_after_pocahontas;
}

// This will increase the tribal alarm but taking into account
// scaling based on capital status of dwelling.
void increase_tribal_alarm_from_dwelling(
    Player const& player, Dwelling const& dwelling, double delta,
    int& tribal_alarm ) {
  if( dwelling.is_capital )
    delta *= config_natives.alarm.tribal_alarm_scale_for_capital;
  increase_tribal_alarm( player, delta, tribal_alarm );
}

} // namespace

/****************************************************************
** Public API
*****************************************************************/
void increase_tribal_alarm( Player const& player, double delta,
                            int& tribal_alarm ) {
  if( player.fathers.has[e_founding_father::pocahontas] )
    delta = scale_alarm_delta_for_pocahontas( delta );
  tribal_alarm =
      clamp_round_tribal_alarm( tribal_alarm + delta );
}

e_enter_dwelling_reaction reaction_for_dwelling(
    Player const& player, Tribe const& tribe ) {
  if( !tribe.relationship[player.type].encountered )
    // Not yet made contact.
    return e_enter_dwelling_reaction::wave_happily;
  TribeRelationship const& relationship =
      tribe.relationship[player.type];
  if( relationship.at_war )
    return e_enter_dwelling_reaction::scalps_and_war_drums;
  int const alarm = relationship.tribal_alarm;
  CHECK_GE( alarm, 0 );
  CHECK_LE( alarm, 100 );
  // The below assumes there are five elements in the enum; if
  // that ever changes then the calculation must be redone.
  static_assert( refl::enum_count<e_enter_dwelling_reaction> ==
                 5 );
  // 100/20 == 5
  int const category = alarm / 20;
  return static_cast<e_enter_dwelling_reaction>( category );
}

void increase_tribal_alarm_from_land_grab(
    SSConst const& ss, Player const& player,
    TribeRelationship& relationship, Coord tile ) {
  auto& conf = config_natives.alarm.land_grab;

  // Base.
  double delta =
      conf.tribal_increase[ss.settings.game_setup_options
                               .difficulty];

  // Prime resource penalty.
  MapSquare const& square = ss.terrain.square_at( tile );
  if( effective_resource( square ).has_value() )
    delta *= conf.prime_resource_scale;

  // Distance falloff.
  UNWRAP_CHECK( dwelling_id,
                is_land_native_owned( ss, player, tile ) );
  Dwelling const& dwelling =
      ss.natives.dwelling_for( dwelling_id );
  int const rect_distance =
      std::max( ss.natives.coord_for( dwelling.id )
                        .chessboard_distance_to( tile ) -
                    1,
                0 );
  delta *= pow( conf.distance_factor, rect_distance );

  CHECK_GE( delta, 0.0 );
  increase_tribal_alarm_from_dwelling(
      player, dwelling, delta, relationship.tribal_alarm );
}

// TODO: is this really dependent on the dwelling that tbe brave
// belongs to?
void increase_tribal_alarm_from_attacking_brave(
    Player const& player, Dwelling const& dwelling,
    TribeRelationship& relationship ) {
  double const delta =
      config_natives.alarm
          .tribal_alarm_increase_from_attacking_brave;
  increase_tribal_alarm_from_dwelling(
      player, dwelling, delta, relationship.tribal_alarm );
}

void increase_tribal_alarm_from_attacking_dwelling(
    Player const& player, Dwelling const& dwelling,
    TribeRelationship& relationship ) {
  double const delta =
      config_natives.alarm
          .tribal_alarm_increase_from_attacking_dwelling;
  increase_tribal_alarm_from_dwelling(
      player, dwelling, delta, relationship.tribal_alarm );
}

void increase_tribal_alarm_from_burial_ground_trespass(
    Player const& player, TribeRelationship& relationship ) {
  // We can't just max out the tribal alarm here; we need to add
  // a delta, since it will be scaled down if the player as Poca-
  // hontas, as in the OG.
  int const delta = 100;
  increase_tribal_alarm( player, delta,
                         relationship.tribal_alarm );
}

int max_tribal_alarm_after_pocahontas() {
  return config_natives.alarm.tribal_alarm_after_pocahontas;
}

int max_tribal_alarm_after_burning_capital() {
  return config_natives.alarm.tribal_alarm_after_burning_capital;
}

e_alarm_category tribe_alarm_category( int tribal_alarm ) {
  if( tribal_alarm < 25 ) return e_alarm_category::content;
  if( tribal_alarm < 50 ) return e_alarm_category::uneasy;
  if( tribal_alarm < 75 ) return e_alarm_category::restless;
  return e_alarm_category::angry;
}

} // namespace rn
