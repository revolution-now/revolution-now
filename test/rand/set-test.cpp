/****************************************************************
**set-test.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-12.
*
* Description: Unit tests for the rand/set module.
*
*****************************************************************/
#include "test/testing.hpp"

// Under test.
#include "src/rand/set.hpp"

// Must be last.
#include "test/catch-common.hpp" // IWYU pragma: keep

namespace rng {
namespace {

using namespace std;

/****************************************************************
** Helpers.
*****************************************************************/
struct Picker {
  Picker( int const n ) : n_( n ) {}

  [[maybe_unused]] int operator()( int, int ) const {
    return n_;
  }

 private:
  int n_ = {};
};

[[nodiscard]] Picker pick( int const n ) { return Picker( n ); }

/****************************************************************
** Test Cases
*****************************************************************/
TEST_CASE( "[rand/set] random_set" ) {
  random_set<string> rs;

  REQUIRE( rs.empty() );
  REQUIRE( rs.size() == 0 );

  rs.insert( "test" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 1 );

  rs.insert( "test" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 1 );

  rs.insert( "hello" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 2 );

  rs.insert( "hello" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 2 );

  rs.insert( "world" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 3 );

  rs.insert( "world" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 3 );

  // test, hello, world

  REQUIRE( rs.pick( pick( 1 ) ) == "hello" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 3 );

  REQUIRE( rs.pick( pick( 0 ) ) == "test" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 3 );

  REQUIRE( rs.pick( pick( 2 ) ) == "world" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 3 );

  rs.erase( "test" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 2 );

  rs.erase( "world" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 1 );

  rs.erase( "hello" );
  REQUIRE( rs.empty() );
  REQUIRE( rs.size() == 0 );

  rs.insert( "world" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 1 );

  rs.erase( "one" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 1 );

  rs.erase( "one" );
  REQUIRE( !rs.empty() );
  REQUIRE( rs.size() == 1 );

  rs.erase( "world" );
  REQUIRE( rs.empty() );
  REQUIRE( rs.size() == 0 );

  rs.erase( "world" );
  REQUIRE( rs.empty() );
  REQUIRE( rs.size() == 0 );
}

TEST_CASE( "[rand/set] random_set/erase bug" ) {
  random_set<string> rs;

  rs.insert( "a" );
  rs.insert( "b" );
  rs.insert( "c" );
  rs.insert( "d" );
  rs.insert( "e" );

  rs.erase( "e" );
  rs.erase( "a" );
  rs.erase( "d" );
  rs.erase( "b" );
  rs.erase( "c" );
  rs.erase( "c" );
}

} // namespace
} // namespace rng
