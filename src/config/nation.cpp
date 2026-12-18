/****************************************************************
**nation.cpp
*
* Project: Revolution Now
*
* Created by dsicilia on 2022-05-31.
*
# Description: Nation-specific config info.
*
*****************************************************************/
#include "nation.hpp"

// refl
#include "refl/ext.hpp"

using namespace std;

namespace rn {

namespace {

using ::base::valid;
using ::base::valid_or;

}

config::nation::Player const& player_obj(
    e_player const player ) {
  return config_nation.players[player];
}

config::nation::Nation const& nation_obj(
    e_nation const nation ) {
  return config_nation.nations[nation];
}

/****************************************************************
** SpecialAbility
*****************************************************************/
valid_or<string> config::nation::SpecialAbility::validate()
    const {
  // NOTE: unfortunately we cannot validate the properties of the
  // unit type fields because that would require config data from
  // another config module which isn't necessarily available
  // while this config is being loaded.

  REFL_VALIDATE( crosses_needed_multiplier > 0.0,
                 "crosses multiplier must be > 0." );

  REFL_VALIDATE(
      native_alarm_multiplier >= 0.0,
      "native_alarm_multiplier multiplier must be >= 0." );

  REFL_VALIDATE(
      price_movement_multiplier >= 0.0,
      "price_movement_multiplier multiplier must be >= 0." );

  REFL_VALIDATE(
      native_settlement_attack_bonus >= 0,
      "native_settlement_attack_bonus must be >= 0." );

  return valid;
}

/****************************************************************
** StartingUnits
*****************************************************************/
valid_or<string> config::nation::StartingUnits::validate()
    const {
  // NOTE: unfortunately we cannot validate the properties of the
  // unit type fields here because that would require config data
  // from another config module (unit-type) which isn't guaran-
  // teed to beavailable while this config is being loaded. This
  // type will instead be validated when it is copied into the
  // exchange key.
  return valid;
}

} // namespace rn
