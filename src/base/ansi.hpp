/****************************************************************
**ansi.hpp
*
* Project: Revolution Now
*
* Created by dsicilia on 2019-06-21.
*
* Description: ANSI terminal code utilities.
*
*****************************************************************/
#pragma once

#include "config.hpp"

// C++ standard library
#include <cstdint>
#include <string>
#include <string_view>

namespace base::ansi {

// Make an ansi escape sequence that sets the given color as a
// foreground/background color.
[[nodiscard]] std::string fg( uint8_t const r, uint8_t const g,
                              uint8_t const b );
[[nodiscard]] std::string bg( uint8_t const r, uint8_t const g,
                              uint8_t const b );

/// Formatting codes
inline std::string const reset      = "\033[m";
inline std::string const bold       = "\033[1m";
inline std::string const dark       = "\033[2m";
inline std::string const underline  = "\033[4m";
inline std::string const blink      = "\033[5m";
inline std::string const reverse    = "\033[7m";
inline std::string const concealed  = "\033[8m";
inline std::string const clear_line = "\033[K";

// Simple foreground colors
inline std::string const black   = "\033[30m";
inline std::string const red     = "\033[31m";
inline std::string const green   = "\033[32m";
inline std::string const yellow  = "\033[33m";
inline std::string const blue    = "\033[34m";
inline std::string const magenta = "\033[35m";
inline std::string const cyan    = "\033[36m";
inline std::string const white   = "\033[37m";
inline std::string const grey    = "\033[38;5;244m";

// Simple background colors
inline std::string const on_black   = "\033[40m";
inline std::string const on_red     = "\033[41m";
inline std::string const on_green   = "\033[42m";
inline std::string const on_yellow  = "\033[43m";
inline std::string const on_blue    = "\033[44m";
inline std::string const on_magenta = "\033[45m";
inline std::string const on_cyan    = "\033[46m";
inline std::string const on_white   = "\033[47m";
inline std::string const on_grey    = "\033[48;5;244m";

// RGB colors.
inline auto const orange    = fg( 255, 165, 0 );
inline auto const on_orange = bg( 255, 165, 0 );

} // namespace base::ansi
