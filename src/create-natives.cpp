/****************************************************************
**create-natives.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-12-22.
*
* Description: Creates tribes and their dwellings and units.
*
*****************************************************************/
#include "create-natives.hpp"

// Revolution Now
#include "irand.hpp"
#include "map-search.hpp"
#include "native-expertise.hpp"
#include "terrain-mgr.hpp"
#include "unit-mgr.hpp"

// config
#include "config/map-gen.rds.hpp"
#include "config/natives.rds.hpp"

// ss
#include "ss/key.rds.hpp"
#include "ss/map-matrix.hpp"
#include "ss/natives.hpp"
#include "ss/ref.hpp"

// rand
#include "rand/set.hpp"

// gfx
#include "gfx/iter.hpp"
#include "gfx/matrix.hpp"

// C++ standard library
#include <functional>
#include <ranges>

namespace rv = ::std::ranges::views;

namespace rn {

namespace {

using namespace std;

using ::base::maybe;
using ::gfx::matrix;
using ::gfx::point;
using ::gfx::rect;
using ::gfx::rect_iterator;
using ::gfx::size;
using ::refl::enum_map;
using ::refl::enum_values;
using ::rng::random_set;
using ::rv::iota;

int constexpr kCellSize = 5;
static_assert( kCellSize % 2 == 1 );

// The OG starts cells at (0,0) which for us corresponds to
// (-1,1) if we want the same alignment.
size const kCellOffset{ .w = -1, .h = -1 };

[[nodiscard]] point cell_of( point const p ) {
  point const og = p - kCellOffset;
  // The division below won't work right if coords are negative.
  CHECK_GE( og.x, 0 );
  CHECK_GE( og.y, 0 );
  return og / kCellSize;
};

} // namespace

/****************************************************************
** Public API.
*****************************************************************/
DwellingId add_dwelling( MapMatrix& m, NativesState& natives,
                         IRand& rand, e_tribe const tribe_type,
                         bool const is_capital,
                         point const location ) {
  natives.create_or_get_tribe( tribe_type );

  MapSquare& square      = m[location];
  square.road            = true;
  square.lost_city_rumor = false;
  CHECK( square.overlay != e_land_overlay::mountains );
  CHECK( square.overlay != e_land_overlay::hills );

  // NOTE: this returns an empty (unregistered) dwelling object,
  // so it should only be used when adding the dwelling; there-
  // after, the real dwelling object should be retrieved and
  // used.
  auto const create_dwelling = [&] -> Dwelling {
    Dwelling d;
    d.id         = 0;
    d.is_capital = is_capital;
    // NOTE: capitals and non-capitals have different max popula-
    // tions, but the OG starts all dwellings (including capi-
    // tals) off at the same standard population (this might have
    // been due to a bug in the OG, but it is not clear whether
    // this was intended or not). Then the capitals will slowly
    // grow to the slightly higher max population.
    d.population =
        config_natives.tribes[tribe_type].max_population;
    d.growth_counter = 0;
    d.teaches        = {}; // Done further below.
    d.trading        = {}; // TODO
    d.relationship   = {}; // TODO
    d.has_taught     = false;
    return d;
  };

  DwellingId const dwelling_id = natives.add_dwelling(
      tribe_type, location, create_dwelling() );
  Dwelling& dwelling = natives.dwelling_for( dwelling_id );

  // Mark the land around the dwelling as owned by this one. If
  // it's already owned by another dwelling that's ok, we'll just
  // overwrite it.
  auto const mark_owned = [&]( point const tile ) {
    natives.mark_land_owned( dwelling_id, tile );
  };
  mark_owned( location );
  auto const level = config_natives.tribes[tribe_type].level;
  auto const radius =
      config_natives.dwelling_types[level].radius;
  switch( radius ) {
    case e_dwelling_radius::small:
      on_surrounding( m, location, [&]( point const p ) {
        mark_owned( p );
      } );
      break;
    case e_dwelling_radius::large:
      on_surrounding_36( m, location,
                         [&]( point const p, MapSquare const& ) {
                           mark_owned( p );
                         } );
      break;
  }

  dwelling.teaches = select_expertise_for_dwelling(
      rand, dwelling_expertise_weights( as_const( m ),
                                        as_const( natives ),
                                        as_const( dwelling ) ) );

  return dwelling_id;
}

static rect eligible_capital_area( size const sz ) {
  using enum e_cardinal_direction;
  auto const rounded = []( DoublePercent const dp,
                           int const dim ) {
    return clamp( static_cast<int>( round( dim * dp.fraction ) ),
                  0, dim / 2 );
  };
  auto const& buffer =
      config_map_gen.dwelling_generation.capital_buffer;
  rect r;
  r.origin.x = 0000 + rounded( buffer[w], sz.w );
  r.origin.y = 0000 + rounded( buffer[n], sz.h );
  r.size.w   = sz.w - rounded( buffer[e], sz.w );
  r.size.h   = sz.h - rounded( buffer[s], sz.h );
  return r.normalized();
}

bool is_suitable_capital_tile( MapMatrix const& m,
                               point const p ) {
  if( !m.exists( p ) ) return false;
  if( p.y == 0 || p.y == m.size().h - 1 ) return false;
  rect const eligible = eligible_capital_area( m.size() );
  if( !p.is_inside( eligible ) ) return false;
  MapSquare const& square = m[p];
  if( square.surface == e_surface::water ) return false;
  if( square.overlay == e_land_overlay::mountains ) return false;
  if( square.overlay == e_land_overlay::hills ) return false;
  // NOTE: allowed on LCRs though will suppress them if placed
  // there, as in the OG.
  return true;
}

enum_map<e_tribe, maybe<point>> place_capitals(
    NativesSetup const& setup, MapMatrix const& m,
    IRand& rand ) {
  enum_map<e_tribe, maybe<point>> res;
  size const sz = m.size();
  vector<point> available;
  available.reserve( m.size().area() );
  set<point> chosen;
  set<point> chosen_cells;

  auto const compute_westness = [&]( point const p ) {
    int const res = sz.w - p.x;
    CHECK_GT( res, 0 );
    return res;
  };

  // Order of tribes is important here in that we need to place
  // the Inca first, then Aztec, because they need to avoid in-
  // terference from other tribes so that they can be placed on
  // the west side of the map with the desired probability.
  for( e_tribe const tribe_type : enum_values<e_tribe> ) {
    if( !setup.tribes[tribe_type].has_value() ) continue;
    int const alpha = [&] {
      switch( tribe_type ) {
        case rn::e_tribe::inca:
          return 16;
        case rn::e_tribe::aztec:
          return 4;
        case rn::e_tribe::apache:
        case rn::e_tribe::arawak:
        case rn::e_tribe::cherokee:
        case rn::e_tribe::iroquois:
        case rn::e_tribe::sioux:
        case rn::e_tribe::tupi:
          return 0;
      }
    }();

    auto const collect_available =
        [&]( bool const exclude_capital_cells ) {
          available.clear();
          for( point const p : rect_iterator( m.rect() ) ) {
            if( chosen.contains( p ) ) continue;
            if( !is_suitable_capital_tile( m, p ) ) continue;
            if( exclude_capital_cells &&
                chosen_cells.contains( cell_of( p ) ) )
              continue;
            available.push_back( p );
          }
        };
    collect_available( true );
    if( available.empty() )
      // The OG initially tries to avoid placing two capitals in
      // the same cell, but relaxes that requirement after a
      // while, presumably to accomodate extra small land masses
      // with crowding. We don't need a similar relaxing mecha-
      // nism based on iterations because we are gathering all
      // available cells up front. So we can just relax the re-
      // quirement if the initial search didn't yield anything.
      collect_available( false );
    if( available.empty() )
      // The assumption here is that if there is nothing avail-
      // able for the current tribe then there is no point in
      // doing the rest of the tribes, since, at this point, the
      // availability of a cell/tile does not depend on tribe.
      break;

    int const max_westness = [&] {
      int res = 1;
      if( alpha == 0 )
        // unused for unbiased sampling.
        return res;
      for( point const p : available )
        res = std::max( res, compute_westness( p ) );
      return res;
    }();
    CHECK_GE( max_westness, 1 );

    // Rejection sampling. When we are sampling from the avail-
    // able tiles we generally need to bias the sampling toward
    // the west for some tribes (Inca, Aztec) to make it more
    // likely that they appear on the west. The OG does this by
    // imposing an eastern-most boundary for their capitals and
    // then relaxing it as number of iterations (tries) increase.
    // Instead of doing that approach, we just found the effec-
    // tive distribution of final placement of those tribes over
    // the map and just sample the available tiles directly from
    // that distribution. For the Inca and Aztec that distribu-
    // tion is a power law distribution; for all others it is a
    // uniform distribution. Instead of having to construct and
    // sample such a distribution using floating point number-
    // s/rngs, we use integer arithmetic together with "rejection
    // sampling". Rejection sampling means that you select x uni-
    // formly and then reject it based on the value of the dis-
    // tribution, and eventually the values that remain (don't
    // get rejected) will follow the distribution. Since we are
    // dealing with a power law, we can effectively get the value
    // of the distribution by requiring alpha uniform draws to be
    // less than wetness, otherwise reject.
    auto const sample = [&] -> point {
      while( true ) {
        point const p      = rand.pick_one( available );
        int const westness = compute_westness( p );
        bool accept        = true;
        for( int const _ : iota( 0, alpha ) ) {
          if( rand.uniform_int( 0, max_westness - 1 ) >=
              westness ) {
            accept = false;
            break;
          }
        }

        if( accept ) return p;
      }
    };

    auto const min_dist = [&]( point const p ) {
      int64_t res = numeric_limits<int64_t>::max();
      for( point const q : chosen )
        res = std::min( res, ( p - q ).distance_squared() );
      return res;
    };

    // Here we want a point that is far from all the existing
    // capitals that have already been placed. So we pick 8 total
    // samples and take the one that has the largest minimum dis-
    // tance to all others. The number 8 was chosen to best re-
    // produce OG behavior.
    //
    // NOTE: The Arawak is an interesting case. First, the OG
    // tends to bias the placement the Inca and Aztec toward the
    // west half of the map statistically speaking, probably to
    // make them more difficult to encounter, since they are more
    // advanced. However, it does not explicitly bias the place-
    // ment of any other tribe. Therefore, one would expect all
    // the other tribes to have similar statistical placement
    // properties. However, this is not the case. In particular,
    // the Arawak have a strong bias to the right (east) side of
    // the map, almost as strong as the Inca are biased to the
    // left side. The reason for this is because the Arawak tribe
    // comes just after the Inca/Aztec in the tribe enum, and
    // tribes are placed in order. This, coupled with the OG's
    // attempt to maximize distance between capitals, means that
    // when the Arawak capital is placed, the map contains pre-
    // cisely two other tribe capitals, namely the Inca and
    // Aztec, and they tend to be positioned on the left side.
    // Therefore that creates a strong bias that pushes the
    // Arawak to the right side. It seems unlikely that this was
    // intentional on the part of the OG, but it is a very no-
    // ticeable effect. And, due to the different temperaments of
    // the tribes, it therefore has an effect on gameplay and so
    // we will replicate it. Actually, since we similarly try to
    // maximize distance between capitals and because we place
    // them in the same order as the OG, we large inherit that
    // same bias for the Arawak. However, to make it fit just a
    // bit better with the OG, we increase the number of trials
    // for placement of its capital just to nudge the curve a bit
    // more eastward. Once again, it should be emphasized that
    // this Arawak-specific tweak is actually not really neces-
    // sary; we would still get the strong eastward bias for them
    // because our algo is structured similarly overall, but this
    // just helps it to match just a bit better.
    int const samples =
        ( tribe_type == e_tribe::arawak ) ? 24 : 8;
    CHECK_GE( samples, 1 );

    point best = sample();
    if( !chosen.empty() ) {
      int64_t best_dist = min_dist( best );
      for( int const _ : iota( 0, samples - 1 ) ) {
        point const p   = sample();
        int64_t const d = min_dist( p );
        if( d <= best_dist ) continue;
        best      = p;
        best_dist = d;
      }
    }

    res[tribe_type] = best;
    chosen.insert( best );
    chosen_cells.insert( cell_of( best ) );
  }
  return res;
}

void grow_tribes( MapMatrix& m, NativesState& natives,
                  IRand& rand ) {
  random_set<point> frontier;

  // Round up to the nearest cell.
  size const sz_cells =
      ( m.size() - kCellOffset +
        size{ .w = kCellSize - 1, .h = kCellSize - 1 } ) /
      kCellSize;
  rect const r_cells{ .size = sz_cells };

  // This is to avoid the vector<bool> inside matrix which causes
  // issues.
  enum class e_processed {
    no, // must go first.
    yes,
  };
  matrix<e_processed> processed( sz_cells );

  auto const expand_frontier = [&]( point const cell ) {
    for( e_direction const d : enum_values<e_direction> ) {
      point const moved_cell = cell.moved( d );
      if( !moved_cell.is_inside( r_cells ) ) continue;
      if( processed[moved_cell] == e_processed::yes ) continue;
      frontier.insert( moved_cell );
    }
  };

  auto const is_suitable_tile = [&]( point const p ) {
    if( !m.exists( p ) ) return false;
    if( p.y == 0 || p.y == m.size().h - 1 ) return false;
    if( natives.maybe_dwelling_from_coord( p ).has_value() )
      return false;
    MapSquare const& square = m[p];
    if( square.surface == e_surface::water ) return false;
    if( square.overlay == e_land_overlay::mountains )
      return false;
    if( square.overlay == e_land_overlay::hills ) return false;
    if( square.ground == e_biome::swamp ) return false;
    if( square.ground == e_biome::desert ) return false;
    // NOTE: allowed on LCRs though will suppress them if placed
    // there, as in the OG.
    return true;
  };

  auto const random_suitable_tile = [&]( point const cell ) {
    maybe<point> p;
    vector<point> suitable;
    suitable.reserve( 9 );
    point const center =
        cell * kCellSize +
        size{ .w = kCellSize / 2, .h = kCellSize / 2 } +
        kCellOffset;
    for( e_cdirection const d : enum_values<e_cdirection> ) {
      point const moved = center.moved( d );
      if( !is_suitable_tile( moved ) ) continue;
      suitable.push_back( moved );
    }
    if( !suitable.empty() ) p = rand.pick_one( suitable );
    return p;
  };

  set<point> seeds;
  for( auto const& [dwelling_id, state] :
       natives.dwellings_all() )
    seeds.insert( cell_of( state.ownership.location ) );
  // Need to mark all cells as processed before we expand the
  // frontier to avoid adding an adjacent capital into the fron-
  // tier.
  for( point const cell : seeds )
    processed[cell] = e_processed::yes;
  for( point const cell : seeds ) expand_frontier( cell );

  // Order of operations here matters since we want to scale the
  // OG's 84 by map size but avoid using floats.
  int const max_dwellings = 84LL * m.size().area() / ( 56 * 70 );

  while( !frontier.empty() &&
         ssize( natives.dwellings_all() ) < max_dwellings ) {
    point const cell =
        frontier.pick( [&]( int const low, int const hi ) {
          return rand.uniform_int( low, hi );
        } );
    CHECK( processed[cell] == e_processed::no );
    frontier.erase( cell );

    if( auto const p = random_suitable_tile( cell );
        p.has_value() ) {
      UNWRAP_CHECK_T(
          FoundDwelling const found,
          find_nearest_dwelling_all_visibility( natives, *p ) );
      add_dwelling( m, natives, rand, found.tribe_type,
                    /*is_capital=*/false, *p );
    }

    processed[cell] = e_processed::yes;
    expand_frontier( cell );
  }
}

void create_initial_braves( SS& ss ) {
  // Avoid iterating over the unordered map so that we get deter-
  // ministic behavior. The end result is the same in a sense,
  // namely one brave over each dwelling, but they might be cre-
  // ated in a different order which would add some
  // non-determinism. We want to avoid this because the exchange
  // key should determine the game that gets created.
  auto const& unordered_dwellings = ss.natives.dwellings_all();
  auto dwelling_ids = unordered_dwellings |
                      std::ranges::views::keys |
                      std::ranges::to<vector<DwellingId>>();
  ranges::sort( dwelling_ids );
  for( DwellingId const dwelling_id : dwelling_ids ) {
    point const p = ss.natives.coord_for( dwelling_id );
    create_unit_on_map_non_interactive(
        ss, e_native_unit_type::brave, p, dwelling_id );
  }
}

} // namespace rn
