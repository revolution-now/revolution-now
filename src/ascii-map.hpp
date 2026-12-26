/****************************************************************
**ascii-map.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-01-04.
*
* Description: Draws maps to the terminal for tools/testing.
*
*****************************************************************/
#pragma once

// gfx
#include "gfx/cartesian.hpp"

// base
#include "base/maybe.hpp"

// C++ standard library
#include <iosfwd>

namespace rn {

/****************************************************************
** Fwd. Decls.
*****************************************************************/
struct MapSquare;
struct SSConst;

/****************************************************************
** IAsciiMapColorizer
*****************************************************************/
struct IAsciiMapFormatter {
  IAsciiMapFormatter( SSConst const& ss ) : ss_( ss ) {}

  virtual ~IAsciiMapFormatter() = default;

  virtual SSConst const& ss() const { return ss_; }

  struct Format {
    std::string chars;
    base::maybe<std::string> color_fg;
    base::maybe<std::string> color_bg;
  };

  [[nodiscard]] virtual Format format(
      gfx::point above, gfx::point below ) const = 0;

 protected:
  SSConst const& ss_;
};

/****************************************************************
** Public API.
*****************************************************************/
IAsciiMapFormatter const& ascii_map_biome_formatter(
    SSConst const& ss );

IAsciiMapFormatter const& ascii_map_rivers_formatter(
    SSConst const& ss );

IAsciiMapFormatter const& ascii_map_overlay_formatter(
    SSConst const& ss );

IAsciiMapFormatter const& ascii_map_tribe_formatter(
    SSConst const& ss );

void print_ascii_map( IAsciiMapFormatter const& formatter,
                      std::ostream& out );

} // namespace rn
