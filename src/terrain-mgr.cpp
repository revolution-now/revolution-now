/****************************************************************
**terrain-mgr.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2025-12-14.
*
* Description: Helper methods for dealing with terrain.
*
*****************************************************************/
#include "terrain-mgr.hpp"

// Revolution Now
#include "map-square.hpp"

// ss
#include "ss/ref.hpp"
#include "ss/terrain.hpp"

// gfx
#include "gfx/iter.hpp"

// refl
#include "refl/query-enum.hpp"

namespace rn {

namespace {

using namespace std;

using ::base::function_ref;
using ::gfx::point;
using ::gfx::rect;
using ::gfx::rect_iterator;
using ::gfx::size;
using ::refl::enum_values;

// Surrounding 20 tiles, not including center.
static size const kRing20[] = {
  // clang-format off
          {-1,-2},{0,-2},{1,-2},
  {-2,-1},{-1,-1},{0,-1},{1,-1},{2,-1},
  {-2, 0},{-1, 0},       {1, 0},{2, 0},
  {-2, 1},{-1, 1},{0, 1},{1, 1},{2, 1},
          {-1, 2},{0, 2},{1, 2},
  // clang-format on
};

// Surrounding 24 tiles, not including center.
static size const kBox24[] = {
  // clang-format off
  {-2,-2},{-1,-2},{0,-2},{1,-2},{2,-2},
  {-2,-1},{-1,-1},{0,-1},{1,-1},{2,-1},
  {-2, 0},{-1, 0},       {1, 0},{2, 0},
  {-2, 1},{-1, 1},{0, 1},{1, 1},{2, 1},
  {-2, 2},{-1, 2},{0, 2},{1, 2},{2, 2},
  // clang-format on
};

// Surrounding 36 tiles, not including center.
static size const kRing36[] = {
  // clang-format off
                  {-1,-3},{0,-3},{1,-3},
          {-2,-2},{-1,-2},{0,-2},{1,-2},{2,-2},
  {-3,-1},{-2,-1},{-1,-1},{0,-1},{1,-1},{2,-1},{3,-1},
  {-3, 0},{-2, 0},{-1, 0},       {1, 0},{2, 0},{3, 0},
  {-3, 1},{-2, 1},{-1, 1},{0, 1},{1, 1},{2, 1},{3, 1},
          {-2, 2},{-1, 2},{0, 2},{1, 2},{2, 2},
                  {-1, 3},{0, 3},{1, 3},
  // clang-format on
};
static_assert( sizeof( kRing36 ) == 36 * sizeof( size ) );

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
int num_surrounding_land_tiles( MapMatrix const& map,
                                point const tile ) {
  int total        = 0;
  rect const world = map.rect();
  for( e_direction const d : enum_values<e_direction> ) {
    point const moved = tile.moved( d );
    if( !moved.is_inside( world ) ) continue;
    MapSquare const& square = map[moved];
    if( is_water( square ) ) continue;
    ++total;
  }
  return total;
}

int num_surrounding_land_tiles( RealTerrain const& terrain,
                                point const tile ) {
  return num_surrounding_land_tiles( terrain.map, tile );
}

bool is_island( MapMatrix const& m, point const tile ) {
  CHECK( tile.is_inside( m.rect() ) );
  return m[tile].surface == e_surface::land &&
         num_surrounding_land_tiles( m, tile ) == 0;
}

int num_surrounding_land_tiles( SSConst const& ss,
                                point const tile ) {
  int total = 0;
  for( e_direction const d : enum_values<e_direction> ) {
    point const moved = tile.moved( d );
    auto const square = ss.terrain.maybe_square_at( moved );
    if( !square.has_value() ) continue;
    if( is_water( *square ) ) continue;
    ++total;
  }
  return total;
}

bool is_island( SSConst const& ss, point const tile ) {
  return ss.terrain.square_at( tile ).surface ==
             e_surface::land &&
         num_surrounding_land_tiles( ss, tile ) == 0;
}

void on_all_tiles(
    SSConst const& ss,
    function_ref<void( point, MapSquare const& square )> const
        fn ) {
  return on_all_tiles( ss.terrain.real_terrain().map, fn );
}

void on_all_tiles(
    MapMatrix const& m,
    function_ref<void( point, MapSquare const& square )> fn ) {
  rect const world = m.rect();
  for( point const p : rect_iterator( world ) ) fn( p, m[p] );
}

void on_all_tiles(
    MapMatrix& m,
    function_ref<void( point, MapSquare& square )> fn ) {
  rect const world = m.rect();
  for( point const p : rect_iterator( world ) ) fn( p, m[p] );
}

void on_surrounding_20(
    MapMatrix const& m, point const tile,
    function_ref<void( point, MapSquare const& square )> const
        fn ) {
  rect const r = m.rect();
  for( size const sz : kRing20 ) {
    point const p = tile + sz;
    if( !p.is_inside( r ) ) continue;
    fn( p, m[p] );
  }
}

void on_surrounding_20(
    MapMatrix& m, point const tile,
    function_ref<void( point, MapSquare& square )> const fn ) {
  rect const r = m.rect();
  for( size const sz : kRing20 ) {
    point const p = tile + sz;
    if( !p.is_inside( r ) ) continue;
    fn( p, m[p] );
  }
}

void on_surrounding_24(
    MapMatrix const& m, point tile,
    function_ref<void( point, MapSquare const& square )> fn ) {
  rect const r = m.rect();
  for( size const sz : kBox24 ) {
    point const p = tile + sz;
    if( !p.is_inside( r ) ) continue;
    fn( p, m[p] );
  }
}

void on_surrounding_36(
    MapMatrix const& m, point tile,
    function_ref<void( point, MapSquare const& square )> fn ) {
  rect const r = m.rect();
  for( size const sz : kRing36 ) {
    point const p = tile + sz;
    if( !p.is_inside( r ) ) continue;
    fn( p, m[p] );
  }
}

void on_surrounding_36(
    MapMatrix const& m, point tile,
    function_ref<void( point const p )> fn ) {
  rect const r = m.rect();
  for( size const sz : kRing36 ) {
    point const p = tile + sz;
    if( !p.is_inside( r ) ) continue;
    fn( p );
  }
}

void on_surrounding(
    MapMatrix const& m, point const tile,
    function_ref<void( point, MapSquare const& square )> const
        fn ) {
  rect const r = m.rect();
  for( e_direction const d : enum_values<e_direction> ) {
    point const p = tile.moved( d );
    if( !p.is_inside( r ) ) continue;
    fn( p, m[p] );
  }
}

void on_surrounding(
    MapMatrix const& m, point const tile,
    function_ref<void( MapSquare const& square )> const fn ) {
  rect const r = m.rect();
  for( e_direction const d : enum_values<e_direction> ) {
    point const p = tile.moved( d );
    if( !p.is_inside( r ) ) continue;
    fn( m[p] );
  }
}

void on_surrounding(
    SSConst const& ss, point const tile,
    function_ref<void( point, MapSquare const& square )> const
        fn ) {
  return on_surrounding( ss.terrain.real_terrain().map, tile,
                         fn );
}

void on_surrounding(
    SSConst const& ss, point const tile,
    function_ref<void( MapSquare const& square )> const fn ) {
  return on_surrounding( ss.terrain.real_terrain().map, tile,
                         fn );
}

void on_surrounding(
    MapMatrix const& m, point const tile,
    function_ref<void( point const tile )> const fn ) {
  rect const r = m.rect();
  for( e_direction const d : enum_values<e_direction> ) {
    point const p = tile.moved( d );
    if( !p.is_inside( r ) ) continue;
    fn( p );
  }
}

void on_surrounding_cardinal(
    MapMatrix const& m, point const tile,
    function_ref<void( point, MapSquare const&,
                       e_cardinal_direction )> const fn ) {
  rect const r = m.rect();
  for( auto const d : enum_values<e_cardinal_direction> ) {
    point const p = tile.moved( d );
    if( !p.is_inside( r ) ) continue;
    fn( p, m[p], d );
  }
}

void on_surrounding_cardinal(
    MapMatrix& m, point const tile,
    function_ref<void( point, MapSquare&,
                       e_cardinal_direction )> const fn ) {
  rect const r = m.rect();
  for( auto const d : enum_values<e_cardinal_direction> ) {
    point const p = tile.moved( d );
    if( !p.is_inside( r ) ) continue;
    fn( p, m[p], d );
  }
}

void assign_formation( MapSquare& square,
                       e_terrain_formation const formation ) {
  CHECK( square.surface == e_surface::land );
  switch( formation ) {
    case e_terrain_formation::hills:
      square.overlay = e_land_overlay::hills;
      return;
    case e_terrain_formation::mountains:
      square.overlay = e_land_overlay::mountains;
      return;
    case e_terrain_formation::clearing:
      square.overlay.reset();
      return;
  }
}

} // namespace rn
