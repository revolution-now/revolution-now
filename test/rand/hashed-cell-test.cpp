/****************************************************************
**hashed-cell-test.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-20.
*
* Description: Unit tests for the rand/hashed-cell module.
*
*****************************************************************/
#include "test/testing.hpp"

// Under test.
#include "src/rand/hashed-cell.hpp"

// Must be last.
#include "test/catch-common.hpp" // IWYU pragma: keep

// C++ standard library
#include <set>

namespace rng {
namespace {

using namespace std;

using ::gfx::point;
using ::gfx::size;

/****************************************************************
** Data.
*****************************************************************/
size const MAP_SIZE = { .w = 56, .h = 70 };

set<point> const EXPECTED = {
  // clang-format off
  {.x=10, .y=0 }, {.x=27, .y=1 }, {.x=44, .y=1 }, {.x=1,  .y=2 },
  {.x=18, .y=2 }, {.x=7,  .y=3 }, {.x=24, .y=3 }, {.x=41, .y=3 },
  {.x=15, .y=5 }, {.x=32, .y=5 }, {.x=49, .y=5 }, {.x=6,  .y=6 },
  {.x=12, .y=7 }, {.x=29, .y=7 }, {.x=46, .y=7 }, {.x=3,  .y=9 },
  {.x=20, .y=9 }, {.x=37, .y=9 }, {.x=54, .y=9 }, {.x=0,  .y=11},
  {.x=17, .y=11}, {.x=34, .y=11}, {.x=51, .y=12}, {.x=8,  .y=13},
  {.x=25, .y=13}, {.x=42, .y=13}, {.x=5,  .y=15}, {.x=22, .y=15},
  {.x=39, .y=16}, {.x=13, .y=17}, {.x=30, .y=17}, {.x=47, .y=18},
  {.x=10, .y=19}, {.x=27, .y=20}, {.x=44, .y=20}, {.x=1,  .y=21},
  {.x=18, .y=21}, {.x=35, .y=22}, {.x=52, .y=22}, {.x=15, .y=24},
  {.x=32, .y=24}, {.x=49, .y=24}, {.x=6,  .y=25}, {.x=23, .y=26},
  {.x=40, .y=26}, {.x=3,  .y=28}, {.x=20, .y=28}, {.x=37, .y=28},
  {.x=54, .y=28}, {.x=11, .y=30}, {.x=28, .y=30}, {.x=45, .y=30},
  {.x=51, .y=31}, {.x=8,  .y=32}, {.x=25, .y=32}, {.x=42, .y=32},
  {.x=16, .y=34}, {.x=33, .y=34}, {.x=50, .y=34}, {.x=39, .y=35},
  {.x=13, .y=36}, {.x=30, .y=36}, {.x=47, .y=37}, {.x=4,  .y=38},
  {.x=21, .y=38}, {.x=38, .y=38}, {.x=27, .y=39}, {.x=44, .y=39},
  {.x=1,  .y=40}, {.x=18, .y=40}, {.x=35, .y=41}, {.x=52, .y=41},
  {.x=9,  .y=42}, {.x=26, .y=42}, {.x=15, .y=43}, {.x=32, .y=43},
  {.x=49, .y=43}, {.x=6,  .y=44}, {.x=23, .y=45}, {.x=40, .y=45},
  {.x=14, .y=46}, {.x=3,  .y=47}, {.x=20, .y=47}, {.x=37, .y=47},
  {.x=54, .y=47}, {.x=11, .y=49}, {.x=28, .y=49}, {.x=45, .y=49},
  {.x=2,  .y=50}, {.x=8,  .y=51}, {.x=25, .y=51}, {.x=42, .y=51},
  {.x=16, .y=53}, {.x=33, .y=53}, {.x=50, .y=53}, {.x=13, .y=55},
  {.x=30, .y=55}, {.x=47, .y=56}, {.x=4,  .y=57}, {.x=21, .y=57},
  {.x=38, .y=57}, {.x=55, .y=58}, {.x=1,  .y=59}, {.x=18, .y=59},
  {.x=35, .y=60}, {.x=52, .y=60}, {.x=9,  .y=61}, {.x=26, .y=61},
  {.x=43, .y=62}, {.x=6,  .y=63}, {.x=23, .y=64}, {.x=40, .y=64},
  {.x=14, .y=65}, {.x=31, .y=66}, {.x=48, .y=66}, {.x=11, .y=68},
  {.x=28, .y=68}, {.x=45, .y=68}, {.x=2,  .y=69},
  // clang-format on
};

/****************************************************************
** Test Cases
*****************************************************************/
TEST_CASE( "[rand/hashed-cell] some test" ) {
  int const seed = 3;
  HashedCellConfig const conf{
    .weights   = { .x = 17, .y = 19 },
    .cell_size = 4,
    .cycle     = 32,
    .shift     = 8,
    .extra     = false,
  };
  for( int y = 0; y < MAP_SIZE.h; ++y ) {
    for( int x = 0; x < MAP_SIZE.w; ++x ) {
      point const p{ .x = x, .y = y };
      INFO( format( "p={}", p ) );
      bool const has = hashed_cell_placement( conf, p, seed );
      REQUIRE( EXPECTED.contains( p ) == has );
    }
  }
}

} // namespace
} // namespace rng
