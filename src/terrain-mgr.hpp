/****************************************************************
**terrain-mgr.hpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2025-12-14.
*
* Description: Helper methods for dealing with terrain.
*
*****************************************************************/
#pragma once

// gfx
#include "gfx/cartesian.hpp"

// base
#include "base/function-ref.hpp"

namespace rn {

/****************************************************************
** Fwd. Decls.
*****************************************************************/
struct MapSquare;
struct RealTerrain;
struct MapMatrix;
struct SSConst;

enum class e_terrain_formation;

/****************************************************************
** Public API.
*****************************************************************/
[[nodiscard]] int num_surrounding_land_tiles( SSConst const& ss,
                                              gfx::point tile );

[[nodiscard]] int num_surrounding_land_tiles(
    RealTerrain const& terrain, gfx::point tile );

[[nodiscard]] int num_surrounding_land_tiles( MapMatrix const& m,
                                              gfx::point tile );

[[nodiscard]] bool is_island( SSConst const& ss,
                              gfx::point tile );

[[nodiscard]] bool is_island( MapMatrix const& m,
                              gfx::point tile );

void on_all_tiles( SSConst const& ss,
                   base::function_ref<void(
                       gfx::point, MapSquare const& square )>
                       fn );

void on_all_tiles( MapMatrix const& m,
                   base::function_ref<void(
                       gfx::point, MapSquare const& square )>
                       fn );

void on_all_tiles(
    MapMatrix& m,
    base::function_ref<void( gfx::point, MapSquare& square )>
        fn );

void on_surrounding( SSConst const& ss, gfx::point tile,
                     base::function_ref<void(
                         gfx::point, MapSquare const& square )>
                         fn );

void on_surrounding(
    SSConst const& ss, gfx::point tile,
    base::function_ref<void( MapSquare const& square )> fn );

void on_surrounding( MapMatrix const& m, gfx::point tile,
                     base::function_ref<void(
                         gfx::point, MapSquare const& square )>
                         fn );

void on_surrounding(
    MapMatrix const& m, gfx::point tile,
    base::function_ref<void( MapSquare const& square )> fn );

void on_surrounding( MapMatrix const& m, gfx::point tile,
                     base::function_ref<void( gfx::point )> fn );

// NOTE: this does not include the center.
void on_surrounding_20(
    MapMatrix const& m, gfx::point tile,
    base::function_ref<void( gfx::point,
                             MapSquare const& square )>
        fn );

// NOTE: this does not include the center.
void on_surrounding_20(
    MapMatrix& m, gfx::point tile,
    base::function_ref<void( gfx::point, MapSquare& square )>
        fn );

// 5x5 tiles in the square centered on `tile`, minus the center
// tile itself, hence 25-1=24. NOTE: this does not include the
// center.
void on_surrounding_24(
    MapMatrix const& m, gfx::point tile,
    base::function_ref<void( gfx::point,
                             MapSquare const& square )>
        fn );

// A ring of 36 tiles surrounding the given tile. NOTE: this does
// not include the center.
void on_surrounding_36(
    MapMatrix const& m, gfx::point tile,
    base::function_ref<void( gfx::point,
                             MapSquare const& square )>
        fn );

void on_surrounding_36(
    MapMatrix const& m, gfx::point tile,
    base::function_ref<void( gfx::point )> fn );

void on_surrounding_cardinal(
    MapMatrix const& m, gfx::point tile,
    base::function_ref<void( gfx::point, MapSquare const&,
                             gfx::e_cardinal_direction )>
        fn );

void on_surrounding_cardinal(
    MapMatrix& m, gfx::point tile,
    base::function_ref<void( gfx::point, MapSquare&,
                             gfx::e_cardinal_direction )>
        fn );

void assign_formation( MapSquare& square,
                       e_terrain_formation const formation );

} // namespace rn
