/****************************************************************
**types.cpp
*
* Project: Revolution Now
*
* Created by dsicilia on 2021-06-04.
*
* Description: Unit tests for the src/luapp/types.* module.
*
*****************************************************************/
#include "test/testing.hpp"

// Under test.
#include "src/luapp/types.hpp"

// Testing
#include "test/luapp/common.hpp"

// luapp
#include "src/luapp/c-api.hpp"

// Must be last.
#include "test/catch-common.hpp"

namespace lua {
namespace {

using namespace std;

static_assert( Pushable<nil_t> );
static_assert( PushableViaAdl<nil_t> );
static_assert( !PushableViaTraits<nil_t> );
static_assert( !Gettable<nil_t> );
static_assert( !GettableViaAdl<nil_t> );
static_assert( !GettableViaTraits<nil_t> );
static_assert( !HasTraitsNvalues<nil_t> );

static_assert( Pushable<int> );
static_assert( PushableViaAdl<int> );
static_assert( !PushableViaTraits<int> );
static_assert( Gettable<int> );
static_assert( GettableViaAdl<int> );
static_assert( !GettableViaTraits<int> );
static_assert( !HasTraitsNvalues<int> );

static_assert( Pushable<int64_t> );
static_assert( PushableViaAdl<int64_t> );
static_assert( !PushableViaTraits<int64_t> );
static_assert( Gettable<int64_t> );
static_assert( GettableViaAdl<int64_t> );
static_assert( !GettableViaTraits<int64_t> );
static_assert( !HasTraitsNvalues<int64_t> );

static_assert( Pushable<unsigned long> );
static_assert( PushableViaAdl<unsigned long> );
static_assert( !PushableViaTraits<unsigned long> );
static_assert( Gettable<unsigned long> );
static_assert( GettableViaAdl<unsigned long> );
static_assert( !GettableViaTraits<unsigned long> );
static_assert( !HasTraitsNvalues<unsigned long> );

static_assert( Pushable<unsigned int> );
static_assert( PushableViaAdl<unsigned int> );
static_assert( !PushableViaTraits<unsigned int> );
static_assert( Gettable<unsigned int> );
static_assert( GettableViaAdl<unsigned int> );
static_assert( !GettableViaTraits<unsigned int> );
static_assert( !HasTraitsNvalues<unsigned int> );

static_assert( Pushable<int16_t> );
static_assert( PushableViaAdl<int16_t> );
static_assert( !PushableViaTraits<int16_t> );
static_assert( Gettable<int16_t> );
static_assert( GettableViaAdl<int16_t> );
static_assert( !GettableViaTraits<int16_t> );
static_assert( !HasTraitsNvalues<int16_t> );

static_assert( Pushable<char[6]> );
static_assert( PushableViaAdl<char[6]> );
static_assert( !PushableViaTraits<char[6]> );
static_assert( !Gettable<char[6]> );
static_assert( !GettableViaAdl<char[6]> );
static_assert( !GettableViaTraits<char[6]> );
static_assert( !HasTraitsNvalues<char[6]> );

static_assert( Pushable<string> );
static_assert( PushableViaAdl<string> );
static_assert( !PushableViaTraits<string> );
static_assert( Gettable<string> );
static_assert( GettableViaAdl<string> );
static_assert( !GettableViaTraits<string> );
static_assert( !HasTraitsNvalues<string> );

static_assert( Pushable<string_view> );
static_assert( PushableViaAdl<string_view> );
static_assert( !PushableViaTraits<string_view> );
static_assert( !Gettable<string_view> );
static_assert( !GettableViaAdl<string_view> );
static_assert( !GettableViaTraits<string_view> );
static_assert( !HasTraitsNvalues<string_view> );

static_assert( Pushable<char const*> );
static_assert( PushableViaAdl<char const*> );
static_assert( !PushableViaTraits<char const*> );
static_assert( !Gettable<char const*> );
static_assert( !GettableViaAdl<char const*> );
static_assert( !GettableViaTraits<char const*> );
static_assert( !HasTraitsNvalues<char const*> );

static_assert( Pushable<char*> );
static_assert( PushableViaAdl<char*> );
static_assert( !PushableViaTraits<char*> );
static_assert( !Gettable<char*> );
static_assert( !GettableViaAdl<char*> );
static_assert( !GettableViaTraits<char*> );
static_assert( !HasTraitsNvalues<char*> );

static_assert( Pushable<boolean> );
static_assert( PushableViaAdl<boolean> );
static_assert( !PushableViaTraits<boolean> );
static_assert( Gettable<boolean> );
static_assert( GettableViaAdl<boolean> );
static_assert( !GettableViaTraits<boolean> );
static_assert( !HasTraitsNvalues<boolean> );

static_assert( Pushable<long long> );
static_assert( PushableViaAdl<long long> );
static_assert( !PushableViaTraits<long long> );
static_assert( !Gettable<long long> );
static_assert( !GettableViaAdl<long long> );
static_assert( !GettableViaTraits<long long> );
static_assert( !HasTraitsNvalues<long long> );

static_assert( Pushable<uint32_t> );
static_assert( PushableViaAdl<uint32_t> );
static_assert( !PushableViaTraits<uint32_t> );
static_assert( Gettable<uint32_t> );
static_assert( GettableViaAdl<uint32_t> );
static_assert( !GettableViaTraits<uint32_t> );
static_assert( !HasTraitsNvalues<uint32_t> );

static_assert( Pushable<uint64_t> );
static_assert( PushableViaAdl<uint64_t> );
static_assert( !PushableViaTraits<uint64_t> );
static_assert( Gettable<uint64_t> );
static_assert( GettableViaAdl<uint64_t> );
static_assert( !GettableViaTraits<uint64_t> );
static_assert( !HasTraitsNvalues<uint64_t> );

static_assert( Pushable<float> );
static_assert( PushableViaAdl<float> );
static_assert( !PushableViaTraits<float> );
// May need these in the future, but maybe not.
static_assert( !Gettable<float> );
static_assert( !GettableViaAdl<float> );
static_assert( !GettableViaTraits<float> );
static_assert( !HasTraitsNvalues<float> );

static_assert( Pushable<void*> );
static_assert( PushableViaAdl<void*> );
static_assert( !PushableViaTraits<void*> );
static_assert( Gettable<void*> );
static_assert( GettableViaAdl<void*> );
static_assert( !GettableViaTraits<void*> );
static_assert( !HasTraitsNvalues<void*> );

static_assert( !Pushable<void> );
static_assert( !PushableViaAdl<void> );
static_assert( !PushableViaTraits<void> );
static_assert( !Gettable<void> );
static_assert( !GettableViaAdl<void> );
static_assert( !GettableViaTraits<void> );
static_assert( HasTraitsNvalues<void> );
static_assert( nvalues_for<void>() == 0 );

static_assert( Pushable<lightuserdata> );
static_assert( PushableViaAdl<lightuserdata> );
static_assert( !PushableViaTraits<lightuserdata> );
static_assert( Gettable<lightuserdata> );
static_assert( GettableViaAdl<lightuserdata> );
static_assert( !GettableViaTraits<lightuserdata> );
static_assert( !HasTraitsNvalues<lightuserdata> );

// Use rthread instead.
static_assert( !Pushable<cthread> );
static_assert( !PushableViaAdl<cthread> );
static_assert( !PushableViaTraits<cthread> );
static_assert( !Gettable<cthread> );
static_assert( !GettableViaAdl<cthread> );
static_assert( !GettableViaTraits<cthread> );
static_assert( !HasTraitsNvalues<cthread> );

static_assert( Pushable<integer> );
static_assert( PushableViaAdl<integer> );
static_assert( !PushableViaTraits<integer> );
static_assert( Gettable<integer> );
static_assert( GettableViaAdl<integer> );
static_assert( !GettableViaTraits<integer> );
static_assert( !HasTraitsNvalues<integer> );

static_assert( Pushable<uinteger> );
static_assert( PushableViaAdl<uinteger> );
static_assert( !PushableViaTraits<uinteger> );
static_assert( Gettable<uinteger> );
static_assert( GettableViaAdl<uinteger> );
static_assert( !GettableViaTraits<uinteger> );
static_assert( !HasTraitsNvalues<uinteger> );

LUA_TEST_CASE( "[types] push" ) {
  push( L, nil );
  REQUIRE( C.type_of( -1 ) == type::nil );
  C.pop();

  push( L, 5 );
  REQUIRE( C.type_of( -1 ) == type::number );
  REQUIRE( C.isinteger( -1 ) );
  REQUIRE( C.get<int>( -1 ) == 5 );
  C.pop();

  push( L, int16_t{ 5 } );
  REQUIRE( C.type_of( -1 ) == type::number );
  REQUIRE( C.isinteger( -1 ) );
  REQUIRE( C.get<int>( -1 ) == 5 );
  C.pop();

  push( L, 5u );
  REQUIRE( C.type_of( -1 ) == type::number );
  REQUIRE( C.isinteger( -1 ) );
  REQUIRE( C.get<unsigned int>( -1 ) == 5u );
  C.pop();

  push( L, 5.0 );
  REQUIRE( C.type_of( -1 ) == type::number );
  REQUIRE_FALSE( C.isinteger( -1 ) );
  REQUIRE( C.get<double>( -1 ) == 5.0 );
  C.pop();

  push( L, 5.5 );
  REQUIRE( C.type_of( -1 ) == type::number );
  REQUIRE_FALSE( C.isinteger( -1 ) );
  REQUIRE( C.get<double>( -1 ) == 5.5 );
  C.pop();

  push( L, true );
  REQUIRE( C.type_of( -1 ) == type::boolean );
  REQUIRE( C.get<bool>( -1 ) == true );
  C.pop();

  push( L, (void*)L );
  REQUIRE( C.type_of( -1 ) == type::lightuserdata );
  REQUIRE( C.get<void*>( -1 ) == L );
  C.pop();

  push( L, "hello" );
  REQUIRE( C.type_of( -1 ) == type::string );
  REQUIRE( C.get<string>( -1 ) == "hello" );
  C.pop();
}

LUA_TEST_CASE( "[types] get" ) {
  push( L, nil );
  REQUIRE( get<bool>( L, -1 ) == false );
  REQUIRE( get<boolean>( L, -1 ) == false );
  REQUIRE( get<int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<uint64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned long>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int16_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<integer>( L, -1 ) == unexpected{} );
  REQUIRE( get<uinteger>( L, -1 ) == unexpected{} );
  REQUIRE( get<double>( L, -1 ) == unexpected{} );
  REQUIRE( get<floating>( L, -1 ) == unexpected{} );
  REQUIRE( get<lightuserdata>( L, -1 ) == unexpected{} );
  REQUIRE( get<void*>( L, -1 ) == unexpected{} );
  REQUIRE( get<string>( L, -1 ) == unexpected{} );
  C.pop();

  push( L, 5 );
  REQUIRE( get<bool>( L, -1 ) == true );
  REQUIRE( get<boolean>( L, -1 ) == true );
  REQUIRE( get<int>( L, -1 ) == 5 );
  REQUIRE( get<int64_t>( L, -1 ) == 5 );
  REQUIRE( get<uint64_t>( L, -1 ) == 5u );
  REQUIRE( get<unsigned long>( L, -1 ) == 5u );
  REQUIRE( get<unsigned int>( L, -1 ) == 5u );
  REQUIRE( get<int16_t>( L, -1 ) == 5 );
  REQUIRE( get<integer>( L, -1 ) == 5 );
  REQUIRE( get<uinteger>( L, -1 ) == 5u );
  REQUIRE( get<double>( L, -1 ) == 5.0 );
  REQUIRE( get<floating>( L, -1 ) == 5.0 );
  REQUIRE( get<lightuserdata>( L, -1 ) == unexpected{} );
  REQUIRE( get<void*>( L, -1 ) == unexpected{} );
  REQUIRE( get<string>( L, -1 ) == "5" );
  C.pop();

  push( L, -5 );
  REQUIRE( get<bool>( L, -1 ) == true );
  REQUIRE( get<boolean>( L, -1 ) == true );
  REQUIRE( get<int>( L, -1 ) == -5 );
  REQUIRE( get<int64_t>( L, -1 ) == -5 );
  REQUIRE( get<uint64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned long>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int16_t>( L, -1 ) == -5 );
  REQUIRE( get<integer>( L, -1 ) == -5 );
  REQUIRE( get<uinteger>( L, -1 ) == unexpected{} );
  REQUIRE( get<double>( L, -1 ) == -5.0 );
  REQUIRE( get<floating>( L, -1 ) == -5.0 );
  REQUIRE( get<lightuserdata>( L, -1 ) == unexpected{} );
  REQUIRE( get<void*>( L, -1 ) == unexpected{} );
  REQUIRE( get<string>( L, -1 ) == "-5" );
  C.pop();

  push( L, 5.0 );
  REQUIRE( get<bool>( L, -1 ) == true );
  REQUIRE( get<boolean>( L, -1 ) == true );
  REQUIRE( get<int>( L, -1 ) == 5 );
  REQUIRE( get<int64_t>( L, -1 ) == 5 );
  REQUIRE( get<uint64_t>( L, -1 ) == 5u );
  REQUIRE( get<unsigned long>( L, -1 ) == 5u );
  REQUIRE( get<unsigned int>( L, -1 ) == 5u );
  REQUIRE( get<int16_t>( L, -1 ) == 5 );
  REQUIRE( get<integer>( L, -1 ) == 5 );
  REQUIRE( get<uinteger>( L, -1 ) == 5u );
  REQUIRE( get<double>( L, -1 ) == 5.0 );
  REQUIRE( get<floating>( L, -1 ) == 5.0 );
  REQUIRE( get<lightuserdata>( L, -1 ) == unexpected{} );
  REQUIRE( get<void*>( L, -1 ) == unexpected{} );
  REQUIRE( get<string>( L, -1 ) == "5.0" );
  C.pop();

  push( L, 5.5 );
  REQUIRE( get<bool>( L, -1 ) == true );
  REQUIRE( get<boolean>( L, -1 ) == true );
  REQUIRE( get<int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<uint64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned long>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int16_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<integer>( L, -1 ) == unexpected{} );
  REQUIRE( get<uinteger>( L, -1 ) == unexpected{} );
  REQUIRE( get<double>( L, -1 ) == 5.5 );
  REQUIRE( get<floating>( L, -1 ) == 5.5 );
  REQUIRE( get<lightuserdata>( L, -1 ) == unexpected{} );
  REQUIRE( get<void*>( L, -1 ) == unexpected{} );
  REQUIRE( get<string>( L, -1 ) == "5.5" );
  C.pop();

  push( L, true );
  REQUIRE( get<bool>( L, -1 ) == true );
  REQUIRE( get<boolean>( L, -1 ) == true );
  REQUIRE( get<int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<uint64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned long>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int16_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<integer>( L, -1 ) == unexpected{} );
  REQUIRE( get<uinteger>( L, -1 ) == unexpected{} );
  REQUIRE( get<double>( L, -1 ) == unexpected{} );
  REQUIRE( get<floating>( L, -1 ) == unexpected{} );
  REQUIRE( get<lightuserdata>( L, -1 ) == unexpected{} );
  REQUIRE( get<void*>( L, -1 ) == unexpected{} );
  REQUIRE( get<string>( L, -1 ) == unexpected{} );
  C.pop();

  push( L, (void*)L );
  REQUIRE( get<bool>( L, -1 ) == true );
  REQUIRE( get<boolean>( L, -1 ) == true );
  REQUIRE( get<int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<uint64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned long>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int16_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<integer>( L, -1 ) == unexpected{} );
  REQUIRE( get<uinteger>( L, -1 ) == unexpected{} );
  REQUIRE( get<double>( L, -1 ) == unexpected{} );
  REQUIRE( get<floating>( L, -1 ) == unexpected{} );
  REQUIRE( get<lightuserdata>( L, -1 )
               .value_or( lightuserdata{ nullptr } )
               .get() == (void*)L );
  REQUIRE( get<void*>( L, -1 ) == (void*)L );
  REQUIRE( get<string>( L, -1 ) == unexpected{} );
  C.pop();

  push( L, "hello" );
  REQUIRE( get<bool>( L, -1 ) == true );
  REQUIRE( get<boolean>( L, -1 ) == true );
  REQUIRE( get<int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<uint64_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned long>( L, -1 ) == unexpected{} );
  REQUIRE( get<unsigned int>( L, -1 ) == unexpected{} );
  REQUIRE( get<int16_t>( L, -1 ) == unexpected{} );
  REQUIRE( get<integer>( L, -1 ) == unexpected{} );
  REQUIRE( get<uinteger>( L, -1 ) == unexpected{} );
  REQUIRE( get<double>( L, -1 ) == unexpected{} );
  REQUIRE( get<floating>( L, -1 ) == unexpected{} );
  REQUIRE( get<lightuserdata>( L, -1 ) == unexpected{} );
  REQUIRE( get<void*>( L, -1 ) == unexpected{} );
  REQUIRE( get<string>( L, -1 ) == "hello" );
  C.pop();
}

LUA_TEST_CASE( "[types] equality" ) {
  SECTION( "nil with nil" ) {
    REQUIRE( nil == nil );
    REQUIRE( nil == nil_t{} );
  }

  SECTION( "nil with boolean" ) {
    REQUIRE( nil != true );
    REQUIRE( nil != false );
    REQUIRE( true != nil );
    REQUIRE( false != nil );
    boolean b1 = true;
    boolean b2 = false;
    REQUIRE( nil != b1 );
    REQUIRE( nil != b2 );
    REQUIRE( b1 != nil );
    REQUIRE( b2 != nil );
  }

  SECTION( "nil with lightuserdata" ) {
    lightuserdata lud1 = nullptr;
    lightuserdata lud2 = C.newuserdata( 10 );
    REQUIRE( nil != lud1 );
    REQUIRE( lud1 != nil );
    REQUIRE( nil != lud2 );
    REQUIRE( lud2 != nil );
    C.pop();
  }

  SECTION( "nil with integer" ) {
    REQUIRE( nil != 1 );
    REQUIRE( nil != (int)0 );
    REQUIRE( 1 != nil );
    REQUIRE( (int)0 != nil );
    integer i1 = 1;
    integer i2 = 0;
    REQUIRE( nil != i1 );
    REQUIRE( nil != i2 );
    REQUIRE( i1 != nil );
    REQUIRE( i2 != nil );
  }

  SECTION( "nil with uinteger" ) {
    REQUIRE( nil != 1u );
    REQUIRE( nil != (unsigned int)0 );
    REQUIRE( 1u != nil );
    REQUIRE( (unsigned int)0 != nil );
    uinteger i1 = 1u;
    uinteger i2 = 0u;
    REQUIRE( nil != i1 );
    REQUIRE( nil != i2 );
    REQUIRE( i1 != nil );
    REQUIRE( i2 != nil );
  }

  SECTION( "nil with int16_t" ) {
    REQUIRE( nil != 1u );
    REQUIRE( nil != (int16_t)0 );
    REQUIRE( 1u != nil );
    REQUIRE( (int16_t)0 != nil );
    uinteger i1 = 1u;
    uinteger i2 = 0u;
    REQUIRE( nil != i1 );
    REQUIRE( nil != i2 );
    REQUIRE( i1 != nil );
    REQUIRE( i2 != nil );
  }

  SECTION( "nil with floating" ) {
    REQUIRE( nil != 1. );
    REQUIRE( nil != 0. );
    REQUIRE( 1. != nil );
    REQUIRE( 0. != nil );
    floating f1 = 1.;
    floating f2 = 0.;
    REQUIRE( nil != f1 );
    REQUIRE( nil != f2 );
    REQUIRE( f1 != nil );
    REQUIRE( f2 != nil );
  }

  SECTION( "boolean with boolean" ) {
    boolean b1 = true;
    boolean b2 = false;
    REQUIRE( b1 == b1 );
    REQUIRE( b2 == b2 );
    REQUIRE( b1 != b2 );
    REQUIRE( b2 != b1 );
    REQUIRE( b1 == true );
    REQUIRE( b1 != false );
    REQUIRE( true == b1 );
    REQUIRE( false != b1 );
  }

  SECTION( "boolean with lightuserdata" ) {
    lightuserdata lud = C.newuserdata( 10 );
    boolean b         = true;
    REQUIRE( lud != b );
    REQUIRE( b != lud );
    REQUIRE( lud != true );
    REQUIRE( true != lud );
    C.pop();
  }

  // This section has some extra parens around the comparisons to
  // prevent Catch's expression templates from messing up our
  // comparison overload selection.
  SECTION( "boolean with integer" ) {
    boolean b = false;
    integer i = 0;
    REQUIRE( ( b != i ) );
    REQUIRE( ( i != b ) );
    boolean b2 = true;
    integer i2 = 1;
    REQUIRE( ( b2 != i2 ) );
    REQUIRE( ( i2 != b2 ) );
  }

  SECTION( "boolean with uinteger" ) {
    boolean b  = false;
    uinteger i = 0u;
    REQUIRE( ( b != i ) );
    REQUIRE( ( i != b ) );
    boolean b2  = true;
    uinteger i2 = 1u;
    REQUIRE( ( b2 != i2 ) );
    REQUIRE( ( i2 != b2 ) );
  }

  // This section has some extra parens around the comparisons to
  // prevent Catch's expression templates from messing up our
  // comparison overload selection.
  SECTION( "boolean with floating" ) {
    boolean b  = true;
    floating f = 1.;
    REQUIRE( ( b != f ) );
    REQUIRE( ( f != b ) );
  }

  SECTION( "lightuserdata with self" ) {
    lightuserdata lud1 = C.newuserdata( 10 );
    lightuserdata lud2 = C.newuserdata( 10 );
    void* p1           = lud1.get();
    void* p2           = lud2.get();
    REQUIRE( lud1 == lud1 );
    REQUIRE( lud2 == lud2 );
    REQUIRE( lud1 != lud2 );
    REQUIRE( lud2 != lud1 );
    REQUIRE( lud1.get() == p1 );
    REQUIRE( lud1.get() != p2 );
    REQUIRE( p1 == lud1.get() );
    REQUIRE( p2 != lud1.get() );
    int x = {};
    REQUIRE( lud1.get() != &x );
    string s;
    REQUIRE( lud1.get() != &s );
    C.pop( 2 );
  }

  SECTION( "lightuserdata with integer" ) {
    lightuserdata lud = C.newuserdata( 10 );
    integer i         = 1;
    REQUIRE( lud != i );
    REQUIRE( i != lud );
    REQUIRE( lud != 1 );
    REQUIRE( 1 != lud );
    C.pop();
  }

  SECTION( "lightuserdata with uinteger" ) {
    lightuserdata lud = C.newuserdata( 10 );
    uinteger i        = 1u;
    REQUIRE( lud != i );
    REQUIRE( i != lud );
    REQUIRE( lud != 1u );
    REQUIRE( 1u != lud );
    C.pop();
  }

  SECTION( "lightuserdata with floating" ) {
    lightuserdata lud = C.newuserdata( 10 );
    floating f        = 1.;
    REQUIRE( lud != f );
    REQUIRE( f != lud );
    REQUIRE( lud != 1. );
    REQUIRE( 1. != lud );
    C.pop();
  }

  SECTION( "integer with integer" ) {
    integer i1 = 1;
    integer i2 = -4;
    REQUIRE( i1 == i1 );
    REQUIRE( i2 == i2 );
    REQUIRE( i1 != i2 );
    REQUIRE( i2 != i1 );
    REQUIRE( i1 == 1 );
    REQUIRE( i1 != 0 );
    REQUIRE( 1 == i1 );
    REQUIRE( 0 != i1 );
  }

  SECTION( "integer with floating" ) {
    integer i1  = 1;
    integer i2  = -4;
    floating f1 = 1.0;
    floating f2 = -4.3;
    REQUIRE( i1 == f1 );
    REQUIRE( f1 == i1 );
    REQUIRE( i2 != f2 );
    REQUIRE( f2 != i2 );
    integer iz  = 0;
    floating fz = 0.;
    REQUIRE( iz == fz );
    REQUIRE( fz == iz );
  }

  SECTION( "uinteger with floating" ) {
    uinteger i1 = 1u;
    uinteger i2 = 4u;
    floating f1 = 1.0;
    floating f2 = -4.3;
    REQUIRE( i1 == f1 );
    REQUIRE( f1 == i1 );
    REQUIRE( i2 != f2 );
    REQUIRE( f2 != i2 );
    uinteger iz = 0u;
    floating fz = 0.;
    REQUIRE( iz == fz );
    REQUIRE( fz == iz );
  }

  SECTION( "uinteger with uinteger" ) {
    uinteger i1 = 1u;
    uinteger i2 = 4u;
    REQUIRE( i1 == i1 );
    REQUIRE( i2 == i2 );
    REQUIRE( i1 != i2 );
    REQUIRE( i2 != i1 );
    REQUIRE( i1 == 1u );
    REQUIRE( i1 != 0u );
    REQUIRE( 4u == i2 );
    REQUIRE( 0u != i1 );
  }

  SECTION( "floating with floating" ) {
    floating f1 = 1.3;
    floating f2 = -4.5;
    REQUIRE( f1 == f1 );
    REQUIRE( f2 == f2 );
    REQUIRE( f1 != f2 );
    REQUIRE( f2 != f1 );
    REQUIRE( f1 == 1.3 );
    REQUIRE( f1 != 0.0 );
    REQUIRE( 1.3 == f1 );
    REQUIRE( 0.0 != f1 );
  }
}

} // namespace
} // namespace lua
