/****************************************************************
**ansi.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-23.
*
* Description: ANSI terminal code utilities.
*
*****************************************************************/
#include "ansi.hpp"

namespace base::ansi {

namespace {

using namespace std;

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
string fg( uint8_t const r, uint8_t const g, uint8_t const b ) {
  string out;
  out = "\033[38;2";
  out += ';';
  out += to_string( r );
  out += ';';
  out += to_string( g );
  out += ';';
  out += to_string( b );
  out += 'm';
  return out;
}

string bg( uint8_t const r, uint8_t const g, uint8_t const b ) {
  string out;
  out = "\033[48;2";
  out += ';';
  out += to_string( r );
  out += ';';
  out += to_string( g );
  out += ';';
  out += to_string( b );
  out += 'm';
  return out;
}

} // namespace base::ansi
