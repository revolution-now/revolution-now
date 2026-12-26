/****************************************************************
**ansi-test.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-23.
*
* Description: Unit tests for the base/ansi module.
*
*****************************************************************/
#include "test/testing.hpp"

// Under test.
#include "src/base/ansi.hpp"

// Must be last.
#include "test/catch-common.hpp" // IWYU pragma: keep

namespace base::ansi {
namespace {

using namespace std;

/****************************************************************
** Test Cases
*****************************************************************/
TEST_CASE( "[base/ansi] fg/bg" ) {
  REQUIRE( fg( 255, 165, 0 ) == "\033[38;2;255;165;0m" );
  REQUIRE( bg( 255, 165, 0 ) == "\033[48;2;255;165;0m" );
}

} // namespace
} // namespace base::ansi
