/****************************************************************
**cartesian.hpp
*
* Project: Revolution Now
*
* Created by dsicilia on 2022-02-26.
*
* Description: Structs for working in cartesian space.
*
*****************************************************************/
#pragma once

// rds
#include "cartesian.rds.hpp"

// luapp
#include "luapp/ext.hpp"

// refl
#include "refl/ext.hpp"

// base
#include "base/maybe.hpp"

// C++ standard library
#include <algorithm>

namespace lua {
struct any;
}

namespace gfx {

struct drect;
struct rect;

struct DimensionX;
struct DimensionY;
struct DimensionW;
struct DimensionH;

/****************************************************************
** e_side
*****************************************************************/
e_side reverse( e_side s );

/****************************************************************
** e_direction
*****************************************************************/
e_direction_type direction_type( e_direction d );

e_direction reverse_direction( e_direction d );

/****************************************************************
** e_cdirection
*****************************************************************/
base::maybe<e_direction> to_direction( e_cdirection cd );

e_cdirection to_cdirection( e_direction d );

/****************************************************************
** e_cardinal_direction
*****************************************************************/
e_direction to_direction( e_cardinal_direction d );

e_cdirection to_cdirection( e_cardinal_direction d );

e_cardinal_direction reverse_direction( e_cardinal_direction d );

e_cardinal_direction rotated_cw( e_cardinal_direction d );
e_cardinal_direction rotated_ccw( e_cardinal_direction d );

base::maybe<e_cardinal_direction> to_cardinal( e_direction d );

base::maybe<e_cardinal_direction> to_cardinal( e_cdirection d );

/****************************************************************
** e_cardinal_cdirection
*****************************************************************/
base::maybe<e_direction> to_direction( e_cardinal_cdirection d );

e_cdirection to_cdirection( e_cardinal_cdirection d );

e_cardinal_cdirection reverse_direction(
    e_cardinal_cdirection d );

e_cardinal_cdirection rotated_cw( e_cardinal_cdirection d );
e_cardinal_cdirection rotated_ccw( e_cardinal_cdirection d );

base::maybe<e_cardinal_cdirection> to_cardinal_c(
    e_direction d );

base::maybe<e_cardinal_cdirection> to_cardinal_c(
    e_cdirection d );

/****************************************************************
** e_diagonal_direction
*****************************************************************/
e_direction to_direction( e_diagonal_direction d );

base::maybe<e_diagonal_direction> to_diagonal( e_direction d );

base::maybe<e_diagonal_direction> to_diagonal( e_cdirection d );

e_diagonal_direction reverse_direction( e_diagonal_direction d );

e_side side_for( e_diagonal_direction d );

/****************************************************************
** e_diagonal_cdirection
*****************************************************************/
base::maybe<e_direction> to_direction( e_diagonal_cdirection d );

e_cdirection to_cdirection( e_diagonal_cdirection d );

base::maybe<e_diagonal_cdirection> to_diagonal_c(
    e_direction d );

base::maybe<e_diagonal_cdirection> to_diagonal_c(
    e_cdirection d );

e_diagonal_cdirection reverse_direction(
    e_diagonal_cdirection d );

base::maybe<e_side> side_for( e_diagonal_cdirection d );

/****************************************************************
** size
*****************************************************************/
// Note: this type should be passed by value for efficiency.
struct size {
  int w = 0;
  int h = 0;

  template<typename Dimension>
  [[nodiscard]] int get() const {
    if constexpr( std::is_same_v<Dimension, DimensionW> )
      return w;
    else if constexpr( std::is_same_v<Dimension, DimensionH> )
      return h;
    else
      static_assert( !std::is_same_v<Dimension, Dimension> );
  }

  [[nodiscard]] size with_w( int const new_w ) const {
    return size{ .w = new_w, .h = h };
  }

  [[nodiscard]] size with_h( int const new_h ) const {
    return size{ .w = w, .h = new_h };
  }

  [[nodiscard]] size abs() const;

  // Swaps the w and h components.
  [[nodiscard]] size swapped() const;

  [[nodiscard]] bool negative() const { return w < 0 || h < 0; }

  [[nodiscard]] bool fits_inside( size rhs ) const;

  [[nodiscard]] bool empty() const { return w == 0 && h == 0; }

  [[nodiscard]] int area() const { return w * h; }

  [[nodiscard]] size max_with( size const rhs ) const;

  // Returns a dsize; auto is used to avoid circular dependency.
  [[nodiscard]] auto to_double() const;

  // Given a grid size this will round each dimension up to the
  // nearest multiple of that size.
  [[nodiscard]] size rounded_up( size grid_size ) const;

  [[nodiscard]] double pythagorean() const;

  // This is convenient when you want the pythagorean distance
  // measure but are only concerned with relative distances; this
  // removes the floating point arithmetic when it is not needed.
  [[nodiscard]] int64_t distance_squared() const;

  // The minimum number of steps that a king would need on a
  // chessboard to get from one tile to another. This is relevant
  // for computing unit distances.
  [[nodiscard]] int chessboard_distance() const;

  // Multiply both components by the scale and round.
  [[nodiscard]] size multiply_and_round( double scale ) const;

  [[nodiscard]] size operator+( size term ) const;

  [[nodiscard]] size operator-( size term ) const;

  [[nodiscard]] size operator-() const;

  void operator+=( size term );

  [[nodiscard]] size operator*( int scale ) const;

  [[nodiscard]] size operator/( int scale ) const;

  [[nodiscard]] bool operator==( size const& ) const = default;
};

/****************************************************************
** dsize
*****************************************************************/
// Same as above (see comments) but with doubles.
struct dsize {
  double w = 0.0;
  double h = 0.0;

  [[nodiscard]] bool negative() const { return w < 0 || h < 0; }

  [[nodiscard]] size truncated() const {
    return size{ .w = int( w ), .h = int( h ) };
  }

  [[nodiscard]] double pythagorean() const;

  void operator+=( dsize term );

  [[nodiscard]] dsize operator*( double scale ) const;

  [[nodiscard]] dsize operator/( double scale ) const;

  [[nodiscard]] bool operator==( dsize const& ) const = default;
};

inline auto size::to_double() const {
  return dsize{
    .w = static_cast<double>( w ),
    .h = static_cast<double>( h ),
  };
}

/****************************************************************
** point
*****************************************************************/
// Note: this type should be passed by value for efficiency.
struct point {
  int x = 0;
  int y = 0;

  // Useful for generic code; allows referencing a coordinate
  // from the type.
  template<typename Dimension>
  [[nodiscard]] int coordinate() const;

  [[nodiscard]] size distance_from_origin() const {
    return size{ .w = x, .h = y };
  }

  static point origin();

  [[nodiscard]] point point_becomes_origin( point p ) const;
  [[nodiscard]] point origin_becomes_point( point p ) const;

  // Returns a dpoint; auto is used to avoid circular dependency.
  [[nodiscard]] auto to_double() const;

  point with_x( int new_x ) const;
  point with_y( int new_y ) const;

  [[nodiscard]] int dotted( point other ) const;

  // Swaps the x and y components.
  [[nodiscard]] point swapped() const;

  // Sweeps left to right, then top to bottom.
  [[nodiscard]] int rastorized_horizontal( int w ) const;
  // Sweeps top to bottom, then left to right.
  [[nodiscard]] int rastorized_vertical( int h ) const;

  // If this point is outside the rect then it will be brought
  // into the rect by traveling in precisely one straight line in
  // each direction (or possibly only one direction).
  [[nodiscard]] point clamped( rect const& r ) const;

  [[nodiscard]] bool is_inside( rect const& r ) const;

  [[nodiscard]] bool is_adjacent_to( point other ) const;

  [[nodiscard]] bool operator==( point const& ) const = default;

  void operator+=( size const s );

  void operator-=( size const s );

  void operator*=( int scale );

  void operator/=( int scale );

  [[nodiscard]] size operator-( point const rhs ) const;

  [[nodiscard]] point operator-( size const rhs ) const;

  [[nodiscard]] point operator*( int scale ) const;

  [[nodiscard]] point operator/( int scale ) const;

  [[nodiscard]] point operator/( size scale ) const;

  [[nodiscard]] point operator%( int scale ) const;

  [[nodiscard]] point moved_left( int by = 1 ) const;
  [[nodiscard]] point moved_right( int by = 1 ) const;
  [[nodiscard]] point moved_up( int by = 1 ) const;
  [[nodiscard]] point moved_down( int by = 1 ) const;

  [[nodiscard]] point moved( e_direction d ) const;
  [[nodiscard]] point moved( e_cdirection cd ) const;
  [[nodiscard]] point moved( e_cardinal_direction d ) const;
  [[nodiscard]] point moved( e_cardinal_cdirection d ) const;
  [[nodiscard]] point moved( e_diagonal_direction d ) const;
  [[nodiscard]] point moved( e_diagonal_cdirection d ) const;

  [[nodiscard]] point rounded_to_multiple_to_plus_inf(
      size multiple ) const;
  [[nodiscard]] point rounded_to_multiple_to_minus_inf(
      size multiple ) const;

  // Find the direction from this point to `dest`. If dest is not
  // adjacent (or equal, in the second case) to this coord then
  // nothing will be returned.
  base::maybe<e_direction> direction_to( point dest ) const;
  base::maybe<e_cdirection> cdirection_to( point dest ) const;

  // The minimum number of steps that a king would need on a
  // chessboard to get from one tile to another. This is relevant
  // for computing unit distances.
  [[nodiscard]] int chessboard_distance_to(
      point other ) const;

  // This will be a lexical ordering (y, then x) so that we can
  // use points in contexts where they need some well-defined or-
  // dering.
  friend auto operator<=>( point const l, point const r ) {
    if( l.y != r.y ) return l.y <=> r.y;
    return l.x <=> r.x;
  }

  // NOTE: This unfortunately is a bit hacky; we generally want
  // to support exposing gfx::point to lua as point& so that its
  // fields can be modified in place by lua, and that is what
  // happens since it will be reflected to lua using traits (as
  // opposed to ADL) via reflection (lua/ext-refl). However,
  // there are also times when we need to be allow lua to con-
  // struct a value of it and give it to us because it is used as
  // a key in a map and we want lua to be able to index that map.
  // So the relevant method in refl/ext-std will call this if it
  // is available. Not sure of a better solution...
  static lua::lua_expect<point> value_from_lua(
      lua::cthread L, lua::any const& o );
};

/****************************************************************
** dpoint
*****************************************************************/
// Same as above (see comments) but with doubles.
struct dpoint {
  double x = 0.0;
  double y = 0.0;

  [[nodiscard]] dsize distance_from_origin() const {
    return dsize{ .w = x, .h = y };
  }

  [[nodiscard]] point truncated() const {
    return point{ .x = int( x ), .y = int( y ) };
  }

  [[nodiscard]] dpoint clamped( drect const& r ) const;

  [[nodiscard]] bool is_inside( drect const& r ) const;

  [[nodiscard]] dpoint point_becomes_origin( dpoint p ) const;
  [[nodiscard]] dpoint origin_becomes_point( dpoint p ) const;

  [[nodiscard]] dsize fmod( double d ) const;

  void operator+=( dsize s );

  void operator-=( dsize s );

  [[nodiscard]] dpoint operator-( dsize s ) const;

  [[nodiscard]] dsize operator-( dpoint const rhs ) const;

  [[nodiscard]] dpoint operator-() const {
    return dpoint{ .x = -x, .y = -y };
  }

  [[nodiscard]] dpoint operator*( double scale ) const;

  [[nodiscard]] dpoint operator/( double scale ) const;

  [[nodiscard]] dpoint operator/( dsize scale ) const;

  [[nodiscard]] bool operator==( dpoint const& ) const = default;
};

inline auto point::to_double() const {
  return dpoint{ .x = static_cast<double>( x ),
                 .y = static_cast<double>( y ) };
}

/****************************************************************
** interval
*****************************************************************/
// Kind of like a rect except one dimensional.
struct interval {
  int start = {};
  int len   = {};

  [[nodiscard]] bool operator==( interval const& ) const =
      default;
};

/****************************************************************
** rect
*****************************************************************/
// Be careful here since the rect is not guaranteed to be in
// "normalized" form, i.e. where the `origin` member represents
// the upper left in the case that the `size` has a negative com-
// ponent.
//
// Note: this type should be passed by value for efficiency.
struct rect {
  point origin   = {}; // upper left when normalized.
  gfx::size size = {};

  static rect from( point first, point opposite );
  static rect from( point first, struct size sz );

  // Useful for generic code; allows referencing a coordinate
  // from the type.
  template<typename Dimension>
  [[nodiscard]] int coordinate() const;

  // Useful for generic code; allows referencing a width/height
  // from the of the associated dimension, i.e., with Dimension=X
  // it will return the width of type (W).
  template<typename Dimension>
  [[nodiscard]] int length() const;

  [[nodiscard]] int area() const { return size.area(); }

  // Is inside or touching borders.
  [[nodiscard]] bool is_inside( rect const other ) const;

  // Is inside or touching border.
  [[nodiscard]] bool contains( point const p ) const;

  // New rect with the same size but with origin given by `p`.
  [[nodiscard]] rect with_origin( point const p ) const;

  // Same origin, different size.
  [[nodiscard]] rect with_size( struct size const s ) const;

  // Returns the center rounded toward 0.
  [[nodiscard]] point center() const;

  // Will clip off any parts of this rect that fall outside of
  // `other`. If the entire rect falls outside of `other` then it
  // will return nothing. If the borders are just touching then
  // it will return a rect with zero area by whose length covers
  // that portion of overlapped border (i.e., it will be a
  // "line").
  [[nodiscard]] base::maybe<rect> clipped_by(
      rect const other ) const;

  [[nodiscard]] rect normalized() const;

  [[nodiscard]] rect clamped( rect bounds ) const;

  // Returns a drect; auto is used to avoid circular dependency.
  auto to_double() const;

  [[nodiscard]] point nw() const;
  [[nodiscard]] point ne() const;
  [[nodiscard]] point se() const;
  [[nodiscard]] point sw() const;

  [[nodiscard]] point corner( e_diagonal_direction d ) const;
  [[nodiscard]] point point_at( e_cdirection d ) const;
  [[nodiscard]] point point_at( e_direction d ) const;

  [[nodiscard]] int top() const;
  [[nodiscard]] int bottom() const;
  [[nodiscard]] int right() const;
  [[nodiscard]] int left() const;

  [[nodiscard]] interval horizontal_slice() const;
  [[nodiscard]] interval vertical_slice() const;

  [[nodiscard]] rect with_new_right_edge( int edge ) const;
  [[nodiscard]] rect with_new_left_edge( int edge ) const;
  [[nodiscard]] rect with_new_top_edge( int edge ) const;
  [[nodiscard]] rect with_new_bottom_edge( int edge ) const;

  [[nodiscard]] rect point_becomes_origin( point p ) const;
  [[nodiscard]] rect origin_becomes_point( point p ) const;

  [[nodiscard]] rect with_border_added( int n = 1 ) const;

  [[nodiscard]] rect with_inc_size( int n = 1 ) const;
  [[nodiscard]] rect with_dec_size( int n = 1 ) const;
  [[nodiscard]] rect with_inc_size( struct size sz ) const;
  [[nodiscard]] rect with_dec_size( struct size sz ) const;

  [[nodiscard]] rect moved_left( int by = 1 ) const;
  [[nodiscard]] rect moved_right( int by = 1 ) const;
  [[nodiscard]] rect moved_up( int by = 1 ) const;
  [[nodiscard]] rect moved_down( int by = 1 ) const;

  [[nodiscard]] rect moved( e_direction d ) const;
  [[nodiscard]] rect moved( e_cdirection cd ) const;
  [[nodiscard]] rect moved( e_cardinal_direction d ) const;
  [[nodiscard]] rect moved( e_cardinal_cdirection d ) const;
  [[nodiscard]] rect moved( e_diagonal_direction d ) const;
  [[nodiscard]] rect moved( e_diagonal_cdirection d ) const;

  [[nodiscard]] rect moved( struct size sz ) const;

  // Will return y*w + x if the point is in the rect.
  base::maybe<int> rasterize( point p ) const;

  // Result will be the smallest rect that encompasses both
  // this one and the parameter.
  [[nodiscard]] rect uni0n( rect rhs ) const;

  // New coord equal to this one unit of edge trimmed off
  // on all sides.  That is, we will have:
  //
  //   (width,height) ==> (width-2*n,height-2*n)
  //
  // unless one of the dimensions becomes less than zero in which
  // case that dimension will be 0 in the result.
  //
  // For the (x,y) coordinates we will always have:
  //
  //   (x,y) ==> (x+n,y+n)
  //
  // unless one of the dimensions has width 0 in which case
  // that dimension will remain as-is.
  [[nodiscard]] rect with_edges_removed( int n = 1 ) const;

  [[nodiscard]] rect operator*( int scale ) const;

  [[nodiscard]] rect operator/( int scale ) const;

  [[nodiscard]] bool operator==( rect const& ) const = default;
};

/****************************************************************
** drect
*****************************************************************/
// Same as above (see comments) but with doubles.
struct drect {
  dpoint origin = {}; // upper left when normalized.
  dsize size    = {};

  // Will clip off any parts of this rect that fall outside of
  // `other`. If the entire rect falls outside of `other` then it
  // will return nothing. If the borders are just touching then
  // it will return a rect with zero area by whose length covers
  // that portion of overlapped border (i.e., it will be a
  // "line").
  [[nodiscard]] base::maybe<drect> clipped_by(
      drect const other ) const;

  [[nodiscard]] drect normalized() const;

  [[nodiscard]] dpoint nw() const;
  [[nodiscard]] dpoint ne() const;
  [[nodiscard]] dpoint se() const;
  [[nodiscard]] dpoint sw() const;

  [[nodiscard]] double top() const;
  [[nodiscard]] double bottom() const;
  [[nodiscard]] double right() const;
  [[nodiscard]] double left() const;

  [[nodiscard]] rect truncated() const;

  [[nodiscard]] drect clamped( drect bounds ) const;

  [[nodiscard]] drect point_becomes_origin( dpoint p ) const;
  [[nodiscard]] drect origin_becomes_point( dpoint p ) const;

  [[nodiscard]] drect operator*( double scale ) const;

  [[nodiscard]] drect operator/( double scale ) const;

  [[nodiscard]] bool operator==( drect const& ) const = default;
};

inline auto rect::to_double() const {
  return drect{
    .origin = { .x = static_cast<double>( origin.x ),
                .y = static_cast<double>( origin.y ) },
    .size   = { .w = static_cast<double>( size.w ),
                .h = static_cast<double>( size.h ) },
  };
}

/****************************************************************
** Free Functions
*****************************************************************/
[[nodiscard]] dpoint centered_in( dsize s, drect r );

[[nodiscard]] point centered_in( size s, rect r );

// Will return the upper-left coordinate of a rect obtained by
// placing (and centering, where relevant) the area s along the
// given wall or corner of the rect.
[[nodiscard]] point centered_at( size s, rect r,
                                 e_cdirection d );

// These are a few named versions of the centered_at above.
[[nodiscard]] point centered_at_bottom( size const s,
                                        rect const r );
[[nodiscard]] point centered_at_top( size const s,
                                     rect const r );
[[nodiscard]] point centered_at_left( size const s,
                                      rect const r );
[[nodiscard]] point centered_at_right( size const s,
                                       rect const r );

// Get the rect obtained by centering the area of size s on p.
[[nodiscard]] rect centered_on( size s, point p );

/****************************************************************
** oriented_point.
*****************************************************************/
struct oriented_point {
  point anchor           = {};
  e_cdirection placement = {};

  [[nodiscard]] oriented_point point_becomes_origin(
      point p ) const;
  [[nodiscard]] oriented_point origin_becomes_point(
      point p ) const;

  bool operator==( oriented_point const& ) const = default;
};

// Returns the nw corner of a rect whose size is sz and is lo-
// cated at the place and orientation described by op.
point find_placement( oriented_point const& op, size sz );

/****************************************************************
** Combining Operators
*****************************************************************/
[[nodiscard]] point operator+( point p, size s );
[[nodiscard]] point operator+( size s, point p );

[[nodiscard]] dpoint operator+( dpoint p, dsize s );
[[nodiscard]] dpoint operator+( dsize s, dpoint p );

[[nodiscard]] point operator*( point p, size s );
[[nodiscard]] size operator*( size l, size r );

[[nodiscard]] size operator/( size l, size r );

[[nodiscard]] point operator%( point p, size s );
[[nodiscard]] size operator%( size l, size r );

/****************************************************************
** Strong typing/User-defined literals.
*****************************************************************/
struct X {
  int n = 0;

  friend auto operator<=>( X, X ) = default;
  constexpr X operator-() const { return X{ -n }; }
};

struct Y {
  int n = 0;

  friend auto operator<=>( Y, Y ) = default;
  constexpr Y operator-() const { return Y{ -n }; }
};

namespace literals {

inline constexpr auto operator""_x( unsigned long long n ) {
  return X{ .n = static_cast<int>( n ) };
}

inline constexpr auto operator""_y( unsigned long long n ) {
  return Y{ .n = static_cast<int>( n ) };
}

} // namespace literals

// Allows us to write:
//   point p = ( 1_x, 2_y );
//   point p = ( X{1}, Y{2} );
inline constexpr auto operator,( X const x, Y const y ) {
  return ::gfx::point{ .x = x.n, .y = y.n };
}

inline constexpr auto operator,( Y const y, X const x ) {
  return ::gfx::point{ .x = x.n, .y = y.n };
}

} // namespace gfx

/****************************************************************
** Reflection
*****************************************************************/
namespace refl {

// Reflection info for struct X.
template<>
struct traits<gfx::X> {
  using type = gfx::X;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "X";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "n", &gfx::X::n, offsetof( type, n ) },
  };
};

// Reflection info for struct Y.
template<>
struct traits<gfx::Y> {
  using type = gfx::Y;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "Y";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "n", &gfx::Y::n, offsetof( type, n ) },
  };
};

// Reflection info for struct size.
template<>
struct traits<gfx::size> {
  using type = gfx::size;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "size";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "w", &gfx::size::w, offsetof( type, w ) },
    refl::StructField{ "h", &gfx::size::h, offsetof( type, h ) },
  };
};

// Reflection info for struct interval.
template<>
struct traits<gfx::interval> {
  using type = gfx::interval;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "interval";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "start", &gfx::interval::start,
                       offsetof( type, start ) },
    refl::StructField{ "len", &gfx::interval::len,
                       offsetof( type, len ) },
  };
};

// Reflection info for struct dsize.
template<>
struct traits<gfx::dsize> {
  using type = gfx::dsize;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "dsize";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "w", &gfx::dsize::w,
                       offsetof( type, w ) },
    refl::StructField{ "h", &gfx::dsize::h,
                       offsetof( type, h ) },
  };
};

// Reflection info for struct point.
template<>
struct traits<gfx::point> {
  using type = gfx::point;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "point";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "x", &gfx::point::x,
                       offsetof( type, x ) },
    refl::StructField{ "y", &gfx::point::y,
                       offsetof( type, y ) },
  };
};

// Reflection info for struct dpoint.
template<>
struct traits<gfx::dpoint> {
  using type = gfx::dpoint;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "dpoint";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "x", &gfx::dpoint::x,
                       offsetof( type, x ) },
    refl::StructField{ "y", &gfx::dpoint::y,
                       offsetof( type, y ) },
  };
};

// Reflection info for struct rect.
template<>
struct traits<gfx::rect> {
  using type = gfx::rect;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "rect";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "origin", &gfx::rect::origin,
                       offsetof( type, origin ) },
    refl::StructField{ "size", &gfx::rect::size,
                       offsetof( type, size ) } };
};

// Reflection info for struct drect.
template<>
struct traits<gfx::drect> {
  using type = gfx::drect;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name       = "drect";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "origin", &gfx::drect::origin,
                       offsetof( type, origin ) },
    refl::StructField{ "size", &gfx::drect::size,
                       offsetof( type, size ) } };
};

// Reflection info for struct oriented_point.
template<>
struct traits<gfx::oriented_point> {
  using type = gfx::oriented_point;

  static constexpr type_kind kind      = type_kind::struct_kind;
  static constexpr std::string_view ns = "gfx";
  static constexpr std::string_view name = "oriented_point";
  static constexpr bool is_sumtype_alternative = false;

  using template_types = std::tuple<>;

  static constexpr std::tuple fields{
    refl::StructField{ "anchor", &gfx::oriented_point::anchor,
                       offsetof( type, anchor ) },
    refl::StructField{ "placement",
                       &gfx::oriented_point::placement,
                       offsetof( type, placement ) } };
};

} // namespace refl

/****************************************************************
** std::hash
*****************************************************************/
namespace std {

template<>
struct hash<::gfx::point> {
  auto operator()( ::gfx::point const& c ) const noexcept {
    // Required by std::bit_cast.
    static_assert( sizeof( c.x ) == sizeof( uint32_t ) );
    static_assert( sizeof( c.y ) == sizeof( uint32_t ) );
    // This assumes that the coordinate's components will be less
    // than 2^32. If that is violated, then it may not be a good
    // hash function. Also, this should support negative coordi-
    // nates as well.
    uint64_t const flat =
        ( static_cast<uint64_t>( std::bit_cast<uint32_t>( c.y ) )
          << 32 ) +
        static_cast<uint64_t>( std::bit_cast<uint32_t>( c.x ) );
    return hash<uint64_t>{}( flat );
  }
};

template<>
struct hash<::gfx::size> {
  auto operator()( ::gfx::size const& c ) const noexcept {
    // Required by std::bit_cast.
    static_assert( sizeof( c.w ) == sizeof( uint32_t ) );
    static_assert( sizeof( c.h ) == sizeof( uint32_t ) );
    // This assumes that the coordinate's components will be less
    // than 2^32. If that is violated, then it may not be a good
    // hash function. Also, this should support negative coordi-
    // nates as well.
    uint64_t const flat =
        ( static_cast<uint64_t>( std::bit_cast<uint32_t>( c.h ) )
          << 32 ) +
        static_cast<uint64_t>( std::bit_cast<uint32_t>( c.w ) );
    return hash<uint64_t>{}( flat );
  }
};

} // namespace std

// TODO: remove after symbols are renamed.
namespace rn {
using Delta = ::gfx::size;
using Coord = ::gfx::point;
using Rect  = ::gfx::rect;
using X     = int;
using Y     = int;
using W     = int;
using H     = int;
using SX    = int;
using SY    = int;
} // namespace rn
