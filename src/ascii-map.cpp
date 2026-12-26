/****************************************************************
**ascii-map.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-01-04.
*
* Description: Draws maps to the terminal for tools/testing.
*
*****************************************************************/
#include "ascii-map.hpp"

// Revolution Now
#include "map-search.hpp"
#include "map-square.hpp"

// config
#include "config/natives.rds.hpp"

// ss
#include "ss/natives.hpp"
#include "ss/ref.hpp"
#include "ss/terrain.hpp"

// base
#include "base/ansi.hpp"
#include "base/env.hpp"
#include "base/logger.hpp"

// C++ standard library
#include <ostream>

namespace rn {

namespace {

using namespace std;

using ::base::maybe;
using ::base::nothing;
using ::gfx::pixel;
using ::gfx::point;

std::string const kGrasslandFg = "\033[38;5;34m";
std::string const kGrasslandBg = "\033[48;5;34m";

std::string const kSavannahFg = "\033[38;5;49m";
std::string const kSavannahBg = "\033[48;5;49m";

std::string const kArcticFg = "\033[38;5;255m";
std::string const kArcticBg = "\033[48;5;255m";

std::string const kDesertFg = "\033[38;5;221m";
std::string const kDesertBg = "\033[48;5;221m";

std::string const kPlainsFg = "\033[38;5;208m";
std::string const kPlainsBg = "\033[48;5;208m";

std::string const kTundraFg = "\033[38;5;230m";
std::string const kTundraBg = "\033[48;5;230m";

std::string const kPrairieFg = "\033[38;5;226m";
std::string const kPrairieBg = "\033[48;5;226m";

// std::string const kOceanFg = "\033[38;5;4m";
// std::string const kOceanBg = "\033[48;5;4m";
std::string const kOceanFg = base::ansi::black;
std::string const kOceanBg = base::ansi::on_black;

struct AsciiMapBiomeFormatter : IAsciiMapFormatter {
  using IAsciiMapFormatter::IAsciiMapFormatter;

  Format format( point const p_above,
                 point const p_below ) const override {
    MapSquare const& above = ss_.terrain.square_at( p_above );
    MapSquare const& below = ss_.terrain.square_at( p_below );
    return { "▀", fg_color_for( above ), bg_color_for( below ) };
  }

 private:
  static string fg_color_for( MapSquare const& square ) {
    if( square.surface == e_surface::water ) return kOceanFg;
    switch( square.ground ) {
      using enum e_biome;
      case arctic:
        return kArcticFg;
      case desert:
        return kDesertFg;
      case grassland:
        return kGrasslandFg;
      case marsh:
        return base::ansi::cyan;
      case plains:
        return kPlainsFg;
      case prairie:
        return kPrairieFg;
      case savannah:
        return kSavannahFg;
      case swamp:
        return base::ansi::magenta;
      case tundra:
        return kTundraFg;
    }
  }

  static string bg_color_for( MapSquare const& square ) {
    if( square.surface == e_surface::water ) return kOceanBg;
    switch( square.ground ) {
      using enum e_biome;
      case arctic:
        return kArcticBg;
      case desert:
        return kDesertBg;
      case grassland:
        return kGrasslandBg;
      case marsh:
        return base::ansi::on_cyan;
      case plains:
        return kPlainsBg;
      case prairie:
        return kPrairieBg;
      case savannah:
        return kSavannahBg;
      case swamp:
        return base::ansi::on_magenta;
      case tundra:
        return kTundraBg;
    }
  }
};

struct AsciiMapRiversFormatter : IAsciiMapFormatter {
  using IAsciiMapFormatter::IAsciiMapFormatter;

  Format format( point const p_above,
                 point const p_below ) const override {
    MapSquare const& above = ss_.terrain.square_at( p_above );
    MapSquare const& below = ss_.terrain.square_at( p_below );
    return { "▀", fg_color_for( above ), bg_color_for( below ) };
  }

 private:
  static string fg_color_for( MapSquare const& square ) {
    if( square.surface == e_surface::water ) {
      if( !square.river.has_value() ) return kOceanFg;
      switch( *square.river ) {
        case rn::e_river::minor:
          return base::ansi::red;
        case rn::e_river::major:
          return base::ansi::orange;
      }
    } else {
      if( !square.river.has_value() ) return base::ansi::white;
      switch( *square.river ) {
        case rn::e_river::minor:
          return base::ansi::blue;
        case rn::e_river::major:
          return base::ansi::cyan;
      }
    }
  }

  static string bg_color_for( MapSquare const& square ) {
    if( square.surface == e_surface::water ) {
      if( !square.river.has_value() ) return kOceanBg;
      switch( *square.river ) {
        case rn::e_river::minor:
          return base::ansi::on_red;
        case rn::e_river::major:
          return base::ansi::on_orange;
      }
    } else {
      if( !square.river.has_value() )
        return base::ansi::on_white;
      switch( *square.river ) {
        case rn::e_river::minor:
          return base::ansi::on_blue;
        case rn::e_river::major:
          return base::ansi::on_cyan;
      }
    }
  }
};

struct AsciiMapOverlayFormatter : IAsciiMapFormatter {
  using IAsciiMapFormatter::IAsciiMapFormatter;

  Format format( point const p_above,
                 point const p_below ) const override {
    MapSquare const& above = ss_.terrain.square_at( p_above );
    MapSquare const& below = ss_.terrain.square_at( p_below );
    return { "▀", fg_color_for( above ), bg_color_for( below ) };
  }

 private:
  static string fg_color_for( MapSquare const& square ) {
    if( square.surface == e_surface::water ) return kOceanFg;
    auto const formation = terrain_formation_for( square );
    if( !formation.has_value() ) return base::ansi::green;
    return fg_color_for( *formation );
  }

  static string bg_color_for( MapSquare const& square ) {
    if( square.surface == e_surface::water ) return kOceanBg;
    auto const formation = terrain_formation_for( square );
    if( !formation.has_value() ) return base::ansi::on_green;
    return bg_color_for( *formation );
  }

  static string fg_color_for(
      e_terrain_formation const formation ) {
    switch( formation ) {
      case e_terrain_formation::hills:
        return base::ansi::orange;
      case e_terrain_formation::mountains:
        return base::ansi::cyan;
      case e_terrain_formation::clearing:
        return base::ansi::white;
    }
  }

  static string bg_color_for(
      e_terrain_formation const formation ) {
    switch( formation ) {
      case e_terrain_formation::hills:
        return base::ansi::on_orange;
      case e_terrain_formation::mountains:
        return base::ansi::on_cyan;
      case e_terrain_formation::clearing:
        return base::ansi::on_white;
    }
  }
};

struct AsciiMapTribeFormatter : IAsciiMapFormatter {
  using IAsciiMapFormatter::IAsciiMapFormatter;

  Format format( point const above,
                 point const below ) const override {
    return { "▀", fg_color_for( above ), bg_color_for( below ) };
  }

 private:
  string fg_color_for( point const p ) const {
    MapSquare const& square = ss_.terrain.square_at( p );
    if( square.surface == e_surface::water ) return kOceanFg;
    if( p.y == 0 || p.y == ss_.terrain.world_size_tiles().h - 1 )
      return base::ansi::white;
    auto const found =
        find_nearest_dwelling_all_visibility( ss_.natives, p );
    if( !found.has_value() ) return base::ansi::white;
    Dwelling const& dwelling =
        ss_.natives.dwelling_for( found->id );
    if( found->location == p ) return fg_color_for( dwelling );
    return fg_color_for( found->tribe_type );
  }

  string bg_color_for( point const p ) const {
    MapSquare const& square = ss_.terrain.square_at( p );
    if( square.surface == e_surface::water ) return kOceanBg;
    if( p.y == 0 || p.y == ss_.terrain.world_size_tiles().h - 1 )
      return base::ansi::on_white;
    auto const found =
        find_nearest_dwelling_all_visibility( ss_.natives, p );
    if( !found.has_value() ) return base::ansi::on_white;
    Dwelling const& dwelling =
        ss_.natives.dwelling_for( found->id );
    if( found->location == p ) return bg_color_for( dwelling );
    return bg_color_for( found->tribe_type );
  }

  string fg_color_for( Dwelling const& dwelling ) const {
    if( dwelling.is_capital ) return base::ansi::red;
    return base::ansi::orange;
  }

  string bg_color_for( Dwelling const& dwelling ) const {
    if( dwelling.is_capital ) return base::ansi::on_red;
    return base::ansi::on_orange;
  }

  string fg_color_for( e_tribe const tribe ) const {
    pixel const px = config_natives.tribes[tribe].flag_color;
    return base::ansi::fg( px.r, px.g, px.b );
  }

  string bg_color_for( e_tribe const tribe ) const {
    pixel const px = config_natives.tribes[tribe].flag_color;
    return base::ansi::bg( px.r, px.g, px.b );
  }
};

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
IAsciiMapFormatter const& ascii_map_biome_formatter(
    SSConst const& ss ) {
  static AsciiMapBiomeFormatter const formatter( ss );
  return formatter;
}

IAsciiMapFormatter const& ascii_map_rivers_formatter(
    SSConst const& ss ) {
  static AsciiMapRiversFormatter const formatter( ss );
  return formatter;
}

IAsciiMapFormatter const& ascii_map_overlay_formatter(
    SSConst const& ss ) {
  static AsciiMapOverlayFormatter const formatter( ss );
  return formatter;
}

IAsciiMapFormatter const& ascii_map_tribe_formatter(
    SSConst const& ss ) {
  static AsciiMapTribeFormatter const formatter( ss );
  return formatter;
}

void print_ascii_map( IAsciiMapFormatter const& formatter,
                      ostream& out ) {
  auto const& m      = formatter.ss().terrain.world_map();
  int const columns  = base::os_terminal_columns().value_or( 0 );
  int const n_indent = std::max( columns - m.size().w, 0 ) / 2;
  string const indent = string( n_indent, ' ' );
  auto const bar      = [&] {
    out << indent << "+";
    for( X x = 0; x < 0 + m.size().w; ++x ) out << "-";
    out << "+\n";
  };
  if( m.size().h % 2 != 0 )
    lg.error(
        "The ascii printer requires an even map height for "
        "proper rendering.  An odd map height will cause the "
        "bottom row to be omitted." );
  bar();
  // We need an even map height because we draw two rows per ter-
  // minal row.
  int const h_even = ( m.size().h / 2 ) * 2;
  for( Y y = 0; y < 0 + h_even; y += 2 ) {
    out << indent << format( "|" );
    for( X x = 0; x < 0 + m.size().w; ++x ) {
      auto const fmt = formatter.format(
          { .x = x, .y = y }, { .x = x, .y = y + 1 } );
      out << format( "{}{}{}{}", fmt.color_fg.value_or( "" ),
                     fmt.color_bg.value_or( "" ), fmt.chars,
                     base::ansi::reset );
      if( fmt.chars != " " ) continue;

      bool sea_lane_top     = m[y][x].sea_lane;
      bool seal_lane_bottom = m[y + 1][x].sea_lane;
      if( sea_lane_top || seal_lane_bottom ) {
        int mask = ( ( sea_lane_top ? 1 : 0 ) << 1 ) |
                   ( seal_lane_bottom ? 1 : 0 );
        string c = " ";
        switch( mask ) {
          case 0b01:
            c = "╦";
            break;
          case 0b10:
            c = "╩";
            break;
          case 0b11:
            c = "╬";
            break;
          default:
            SHOULD_NOT_BE_HERE;
        }
        out << format( "{}", c );
        continue;
      }
    }
    out << format( "|\n" );
  }
  bar();
}

} // namespace rn
