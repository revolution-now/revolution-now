/****************************************************************
**key.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-08-08.
*
* Description: Game Exchange Key.
*
*****************************************************************/
#include "key.hpp"

// config
#include "ss/config-unit-type.hpp"

namespace rn {

namespace {

using namespace std;

using ::base::maybe;
using ::base::nothing;
using ::base::valid;
using ::base::valid_or;

} // namespace

/****************************************************************
** StartingUnits
*****************************************************************/
valid_or<string> StartingUnits::validate() const {
  // NOTE: even though the values here will often be taken from
  // the config, the config cannot validate them because it re-
  // quires one config module to query another one which cannot
  // be done at load time. Thus, we must validate them here.
  REFL_VALIDATE( unit_attr( ship ).ship,
                 "starting ship unit must be a ship type" );
  REFL_VALIDATE(
      unit_attr( ship ).can_hold_unit_cargo,
      "starting ship type must be able to hold unit cargo" );
  int const cargo_slots = unit_attr( ship ).cargo_slots;
  REFL_VALIDATE(
      cargo_slots >= 2,
      "starting ship type must have at least two cargo slots" );
  REFL_VALIDATE(
      unit_attr( colonist ).cargo_slots_occupies.has_value(),
      "starting colonist unit type must be storable in cargo" );
  REFL_VALIDATE(
      unit_attr( military ).cargo_slots_occupies.has_value(),
      "starting colonist unit type must be storable in cargo" );
  int const occupies =
      *unit_attr( colonist ).cargo_slots_occupies +
      *unit_attr( military ).cargo_slots_occupies;
  REFL_VALIDATE( occupies <= cargo_slots,
                 "starting land units occupy {} cargo slots in "
                 "total and thus cannot fit into the {} cargo "
                 "slots of the {} ship.",
                 occupies, cargo_slots, ship );
  return valid;
}

/****************************************************************
** NationSetup
*****************************************************************/
valid_or<string> NationSetup::validate() const {
  REFL_VALIDATE( !name.empty(),
                 "nation name must not be empty" );
  return valid;
}

/****************************************************************
** RiverParameters
*****************************************************************/
valid_or<string> RiverParameters::validate() const {
  REFL_VALIDATE( min_length >= 2,
                 "minimum river length must be >= 2" );
  return valid;
}

/****************************************************************
** WeatherValue
*****************************************************************/
valid_or<string> WeatherValue::validate() const {
  REFL_VALIDATE( abs( value ) <= kWeatherValueMaxMagnitude,
                 "A valid temperature or climate value must be "
                 "an integer in the range [-{},{}].",
                 kWeatherValueMaxMagnitude,
                 kWeatherValueMaxMagnitude );
  return valid;
}

/****************************************************************
** PerlinEdgeSuppression
*****************************************************************/
valid_or<string> PerlinEdgeSuppression::validate() const {
  REFL_VALIDATE(
      strength.w >= 0.0,
      "perlin edge suppression strengths must be >= 0.0" );
  REFL_VALIDATE(
      strength.h >= 0.0,
      "perlin edge suppression strengths must be >= 0.0" );
  return valid;
}

/****************************************************************
** GameSettingsSetup
*****************************************************************/
valid_or<string> GameSettingsSetup::validate() const {
  REFL_VALIDATE( starting_year >= 0,
                 "starting_year must be >= 0." );
  return valid;
}

/****************************************************************
** GeneratedMapSetup
*****************************************************************/
valid_or<string> GeneratedMapSetup::validate() const {
  REFL_VALIDATE( size.w >= kMapWidthMin,
                 "map width must be >= {}", kMapWidthMin );
  REFL_VALIDATE( size.h >= kMapHeightMin,
                 "map height must be >= {}", kMapHeightMin );
  REFL_VALIDATE( size.area() > 0, "map area must be > 0" );
  return valid;
}

} // namespace rn
