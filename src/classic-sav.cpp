/****************************************************************
**classic-sav.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2023-11-13.
*
* Description: Interface to the sav library for doing the things
*              that the game does with classic binary save files.
*
*****************************************************************/
#include "classic-sav.hpp"

// Revolution Now
#include "imap-updater.hpp"

// sav
#include "sav/binary.hpp"
#include "sav/bridge.hpp"
#include "sav/map-file.hpp"

// ss
#include "ss/terrain.hpp"

using namespace std;

namespace rn {

namespace {

using ::base::valid;
using ::base::valid_or;

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
valid_or<string> load_classic_binary_map_file(
    std::string const& path, MapMatrix& m ) {
  sav::MapFile map_file;
  GOOD_OR_RETURN( sav::load_map_file( path, map_file ) );
  GOOD_OR_RETURN( bridge::convert_map_to_ng( map_file, m ) );
  return valid;
}

valid_or<string> save_classic_binary_map_file(
    string const& path, MapMatrix const& m ) {
  sav::MapFile map_file;
  GOOD_OR_RETURN( bridge::convert_map_to_og( m, map_file ) );
  GOOD_OR_RETURN( sav::save_map_file( path, map_file ) );
  return valid;
}

valid_or<string> load_classic_binary_sav_file(
    string const& path, RootState& root ) {
  sav::ColonySAV sav_file;
  GOOD_OR_RETURN( sav::load_sav_file( path, sav_file ) );
  // We don't need to use the results of this ID map; it is only
  // if we want to convert the NG data back to OG for a round
  // trip comparison.
  bridge::IdMap const dummy;
  GOOD_OR_RETURN(
      bridge::convert_to_ng( sav_file, root, dummy ) );
  return valid;
}

} // namespace rn
