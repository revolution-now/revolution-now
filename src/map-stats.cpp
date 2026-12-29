/****************************************************************
**map-stats.cpp
*
* Project: Revolution Now
*
* Created by David P. Sicilia on 2026-03-29.
*
* Description: Some map statistics collectors.
*
*****************************************************************/
#include "map-stats.hpp"

// Revolution Now
#include "connectivity.hpp"
#include "gnuplot.hpp"
#include "map-gen.hpp"
#include "map-square.hpp"
#include "terrain-mgr.hpp"

// config
#include "config/map-gen.rds.hpp"

// ss
#include "ss/map-matrix.hpp"
#include "ss/natives.hpp"
#include "ss/ref.hpp"
#include "ss/terrain-enums.rds.hpp"
#include "ss/terrain.hpp"

// gfx
#include "gfx/cartesian.hpp"

// rds
#include "rds/switch-macro.hpp"

// rcl
#include "rcl/emit.hpp"
#include "rcl/parse.hpp"

// cdr
#include "cdr/ext-builtin.hpp"

// refl
#include "refl/enum-map.hpp"

// base
#include "base/ansi.hpp"
#include "base/keyval.hpp"
#include "base/scope-exit.hpp"
#include "base/string.hpp"

// C++ standard library
#include <cmath>
#include <fstream>

namespace rn {

namespace {

using namespace std;

using ::base::lookup;
using ::base::maybe;
using ::base::nothing;
using ::base::str_replace_all;
using ::gfx::matrix;
using ::gfx::point;
using ::gfx::size;
using ::refl::enum_count;
using ::refl::enum_from_string;
using ::refl::enum_map;
using ::refl::enum_values;

/****************************************************************
** Global constants.
*****************************************************************/
static array<e_biome, 9> constexpr kGroundTypes = {
  e_biome::savannah, e_biome::grassland, e_biome::tundra,
  e_biome::plains,   e_biome::prairie,   e_biome::desert,
  e_biome::swamp,    e_biome::marsh,     e_biome::arctic,
};
static_assert( kGroundTypes.size() == enum_count<e_biome> );

/****************************************************************
** BiomeDensityStatsCollector
*****************************************************************/
struct BiomeDensityStatsCollector : IMapStatsCollector {
  BiomeDensityStatsCollector( std::string const& stem );

 public: // IMapStatsCollector
  void collect( SSConst const& ss ) override;
  void summarize() override;
  void write() const override;

 private:
  std::string const stem_;
  size map_sz_ = {};
  std::map<int /*y+1*/, std::map<e_biome, int /*count*/>>
      biome_count_y_;
  std::map<int /*y+1*/, int> land_count_y_;
  int land_total_ = 0;
  int maps_total_ = 0;
};

BiomeDensityStatsCollector::BiomeDensityStatsCollector(
    string const& stem )
  : stem_( stem ) {
  CHECK( !stem_.empty() );
}

void BiomeDensityStatsCollector::collect( SSConst const& ss ) {
  auto const& m = ss.terrain.map_matrix();
  map_sz_       = m.size();
  CHECK(
      map_sz_.h == 70,
      "this stats collector requires the standard map size." );
  ++maps_total_;
  on_all_tiles(
      m, [&]( point const tile, MapSquare const& square ) {
        if( square.surface == e_surface::water ) return;
        ++land_total_;
        ++land_count_y_[tile.y + 1];
        ++biome_count_y_[tile.y + 1][square.ground];
      } );
}

void BiomeDensityStatsCollector::summarize() {}

void BiomeDensityStatsCollector::write() const {
  GnuPlotSettings const settings{
    .title   = format( "Biome Density (generated) ({}) [{}]",
                       stem_, maps_total_ ),
    .x_label = "Map Row (Y)",
    .y_label = "Density",
    .x_range = "1:70",
    .y_range = "0:0.7",
  };
  CsvData csv_data{ .header = { "y" }, .rows = {} };
  for( auto const gt : kGroundTypes )
    csv_data.header.push_back( base::to_str( gt ) );
  fs::path const kGeneratedDir =
      "tools/auto-measure/sav-stats/biomes/generated";
  fs::path const kEmpiricalDir =
      "tools/auto-measure/sav-stats/biomes/empirical";
  for( int y = 0; y < map_sz_.h; ++y ) {
    vector<string> row{ /*y=*/to_string( y + 1 ) };
    for( auto const gt : kGroundTypes ) {
      double value = 0.0;
      {
        auto const biome_count_y_row =
            lookup( biome_count_y_, y + 1 );
        if( !biome_count_y_row.has_value() ) goto skip;
        auto const land_count_y_row =
            lookup( land_count_y_, y + 1 );
        if( !land_count_y_row.has_value() ) goto skip;
        auto const biome_count_y_row_gt =
            lookup( *biome_count_y_row, gt );
        if( !biome_count_y_row_gt.has_value() ) goto skip;
        value =
            double( *biome_count_y_row_gt ) / *land_count_y_row;
      }
    skip:
      row.push_back( to_string( value ) );
    }
    csv_data.rows.push_back( std::move( row ) );
  }
  generate_gnuplot( kGeneratedDir, stem_, settings, csv_data );

  fs::path const ng =
      kGeneratedDir / format( "{}.gnuplot", stem_ );
  fs::path const og =
      kEmpiricalDir / format( "{}.rows.gnuplot", stem_ );
  if( fs::exists( og ) )
    // Remove 6 rows from each end to get rid of noise.
    fmt::println( "rms error: {}", rms_plots( og, ng, 6 ) );
}

/****************************************************************
** RiverStatsCollector
*****************************************************************/
struct RiverStatsCollector : IMapStatsCollector {
  RiverStatsCollector( string const& mode,
                       double const tolerance )
    : mode_( mode ), tolerance_( tolerance ) {
    CHECK( !mode_.empty() );
  }

  void collect( SSConst const& ss ) override {
    auto const& m          = ss.terrain.map_matrix();
    __river_tile_segments_ = {};
    __segments             = {};
    __any_                 = {};
    __num_connected_       = {};

    ++maps_;
    CHECK( map_sz_ == size{} or map_sz_ == m.size() );
    map_sz_ = m.size();

    auto fn = [&]( point const tile, MapSquare const& center ) {
      using enum e_surface;
      using enum e_river;

      // Skip arctic rows.
      if( tile.y == 0 || tile.y == map_sz_.h - 1 ) return;

      ++tiles_;

      maj_by_row_[tile.y];
      min_by_row_[tile.y];
      any_by_row_[tile.y];
      any_on_land_by_row_[tile.y];
      land_by_row_[tile.y];
      water_adjacent_to_land_by_row_[tile.y];
      starts_by_row_[tile.y];

      if( center.surface == water ) {
        ++water_;
        bool has_adjacent_land = false;
        on_surrounding_cardinal(
            m, tile,
            [&]( point const p, MapSquare const& adjacent,
                 e_cardinal_direction const ) {
              // Skip arctic rows.
              if( p.y == 0 || p.y == map_sz_.h - 1 ) return;
              if( adjacent.surface == land )
                has_adjacent_land = true;
            } );
        if( has_adjacent_land ) {
          ++water_adjacent_to_land_;
          ++water_adjacent_to_land_by_row_[tile.y];
        }
      }

      if( center.surface == land ) {
        ++land_;
        ++land_by_row_[tile.y];
      }

      if( center.river.has_value() ) {
        __river_tile_segments_[tile] = 0;
        ++any_;
        ++__any_;
        ++any_by_row_[tile.y];
        if( center.river == minor ) {
          ++min_;
          ++min_by_row_[tile.y];
        }
        if( center.river == major ) {
          ++maj_;
          ++maj_by_row_[tile.y];
        }
        int rivers_surrounding = 0;
        on_surrounding_cardinal(
            m, tile,
            [&]( point const p, MapSquare const& adjacent,
                 e_cardinal_direction const ) {
              // Skip arctic rows.
              if( p.y == 0 || p.y == map_sz_.h - 1 ) return;
              if( adjacent.river.has_value() )
                ++rivers_surrounding;
            } );
        if( rivers_surrounding == 3 ) {
          ++any_forks_;
          if( center.river == minor ) ++min_forks_;
          if( center.river == major ) ++maj_forks_;
        }
        if( rivers_surrounding == 4 ) {
          ++any_crosses_;
          if( center.river == minor ) ++min_crosses_;
          if( center.river == major ) ++maj_crosses_;
        }
        if( center.surface == water ) {
          ++any_on_water_;
          ++starts_;
          ++starts_by_row_[tile.y];
          if( center.river == minor ) ++min_on_water_;
          if( center.river == major ) ++maj_on_water_;
          if( rivers_surrounding == 0 ) {
            ++water_islands_;
            ++any_islands_;
          }
        }
        if( center.surface == land ) {
          ++any_on_land_by_row_[tile.y];
          if( rivers_surrounding == 0 ) {
            ++land_islands_;
            ++any_islands_;
          }
          if( rivers_surrounding == 1 ) ++ends_;
          if( rivers_surrounding == 2 ) {
            auto const has_river = [&]( point const p ) {
              return m[p].river.has_value();
            };
            bool const has_top_bottom =
                has_river( tile.moved_up() ) &&
                has_river( tile.moved_down() );
            bool const has_left_right =
                has_river( tile.moved_left() ) &&
                has_river( tile.moved_right() );
            bool const is_turn =
                not has_top_bottom and not has_left_right;
            if( is_turn ) ++turns_;
          }
        }
      }
    };
    on_all_tiles( m, fn );

    find_connected( m );

    any_squared_           = any_squared_ + __any_ * __any_;
    num_connected_squared_ = num_connected_squared_ +
                             __num_connected_ * __num_connected_;
  }

  void summarize() override {}

  static double compute_stddev( double const s1, double const s2,
                                double const denominator ) {
    return pow( s2 / denominator - pow( s1 / denominator, 2 ),
                .5 );
  }

  void assign_segment( MapMatrix const& m, point const start,
                       int const segment ) {
    using enum e_surface;
    using enum e_river;
    // Should not modify __river_tile_segments_ in this function
    // except when setting the start tile. since we are iterating
    // over it in the calling function.
    auto const& rts        = __river_tile_segments_;
    auto const look_up_rts = [&]( point const p ) -> maybe<int> {
      return base::lookup( rts, p );
    };
    auto const set_rts = [&]( point const p, int const val ) {
      CHECK( p == start );
      CHECK( val > 0 );
      __river_tile_segments_[p] = val;
    };
    CHECK( look_up_rts( start ) == 0,
           "segment for tile {} is not zero, instead it is {}.",
           start, look_up_rts( start ) );
    CHECK( segment > 0 );
    set_rts( start, segment );
    CHECK( m[start].river.has_value() );
    bool const is_this_water = m[start].surface == water;
    auto fn = [&]( point const p, MapSquare const& adjacent,
                   e_cardinal_direction const ) {
      bool const is_surrounding_water =
          adjacent.surface == water;
      // Can't connect a single river segment across two water
      // tiles.
      if( is_this_water && is_surrounding_water ) return;
      if( auto const v = look_up_rts( p );
          v.has_value() && *v > 0 ) {
        CHECK( adjacent.river.has_value() );
        CHECK( *v == segment );
        return;
      }
      if( adjacent.river.has_value() )
        assign_segment( m, p, segment );
    };
    on_surrounding_cardinal( m, start, fn );
  }

  void find_connected( MapMatrix const& m ) {
    for( auto const& [tile, segment] : __river_tile_segments_ ) {
      MapSquare const& square = m[tile];
      CHECK( square.river.has_value(), "tile {} has no river.",
             tile );
      if( segment == 0 ) {
        ++__segments;
        assign_segment( m, tile, __segments );
      }
    }
    on_all_tiles(
        m, [&]( point const tile, MapSquare const& center ) {
          if( !center.river.has_value() ) return;
          // We have a river.
          auto const segment =
              base::lookup( __river_tile_segments_, tile );
          CHECK( segment.has_value(), "tile={}", tile );
          CHECK( *segment > 0, "tile={}, segment={}", tile,
                 *segment );
        } );
    map<int /*segment*/, int> segment_length;
    map<int /*segment*/, bool> segment_has_water;
    auto fn = [&]( point const tile, MapSquare const& center ) {
      using enum e_surface;
      using enum e_river;
      if( !center.river.has_value() ) return;
      int const segment = __river_tile_segments_[tile];
      CHECK( segment > 0 );
      ++segment_length[segment];
      if( center.surface == water )
        segment_has_water[segment] = true;
    };
    on_all_tiles( m, fn );

    int max_length = 0;
    for( int segment = 1; segment <= __segments; ++segment ) {
      int const length = segment_length[segment];
      max_length       = std::max( max_length, length );
      if( length > ssize( lengths_ ) - 1 )
        lengths_.resize( length + 1 );
      CHECK_LT( length, ssize( lengths_ ) );
      ++lengths_[length];
      if( segment_has_water[segment] )
        ++num_with_water_;
      else
        ++num_without_water_;
    }
    num_connected_ += __segments;
    __num_connected_ = __segments;
  }

  void write() const override {
    double const maps  = maps_;
    double const tiles = tiles_ / maps;

    double const land  = land_ / maps;
    double const water = water_ / maps;
    double const water_adjacent_to_land =
        water_adjacent_to_land_ / maps;

    double const maj = maj_ / maps;
    double const min = min_ / maps;
    double const any = any_ / maps;
    double const any_stddev =
        compute_stddev( any_, any_squared_, maps );
    double const any_per_land = any_ / double( land_ );

    double const maj_on_water = maj_on_water_ / maps;
    double const min_on_water = min_on_water_ / maps;
    double const any_on_water = any_on_water_ / maps;

    double const maj_forks = maj_forks_ / maps;
    double const min_forks = min_forks_ / maps;
    double const any_forks = any_forks_ / maps;

    double const maj_crosses = maj_crosses_ / maps;
    double const min_crosses = min_crosses_ / maps;
    double const any_crosses = any_crosses_ / maps;

    double const any_forks_per_connected =
        num_connected_ > 0
            ? any_forks_ / double( num_connected_ )
            : 0;

    double const any_crosses_per_connected =
        num_connected_ > 0
            ? any_crosses_ / double( num_connected_ )
            : 0;

    double const num_connected        = num_connected_ / maps;
    double const num_connected_stddev = compute_stddev(
        num_connected_, num_connected_squared_, maps );
    double const num_connected_per_shore =
        num_connected_ / double( water_adjacent_to_land_ );
    double const num_connected_per_land =
        num_connected_ / double( land_ );

    double const num_with_water    = num_with_water_ / maps;
    double const num_without_water = num_without_water_ / maps;

    double const starts = starts_ / maps;
    double const ends   = ends_ / maps;
    double const turns  = turns_ / maps;

    double const turns_per_connected =
        num_connected_ > 0 ? turns_ / double( num_connected_ )
                           : 0;

    double const land_islands  = land_islands_ / maps;
    double const water_islands = water_islands_ / maps;
    double const any_islands   = any_islands_ / maps;

    double length_avg = 0;
    int total_count   = 0;
    for( int length = 1; length < ssize( lengths_ ); ++length ) {
      int const count = lengths_[length];
      total_count += count;
      length_avg += length * count;
    }
    length_avg /= total_count;

    cdr::table o;
    o["savs"]                      = int( maps );
    o["length_avg"]                = length_avg;
    o["any"]                       = any;
    o["any_stddev"]                = any_stddev;
    o["num_connected"]             = num_connected;
    o["num_connected_stddev"]      = num_connected_stddev;
    o["num_connected_per_shore"]   = num_connected_per_shore;
    o["num_connected_per_land"]    = num_connected_per_land;
    o["land"]                      = land;
    o["water_adjacent_to_land"]    = water_adjacent_to_land;
    o["maj"]                       = maj;
    o["min"]                       = min;
    o["any_per_land"]              = any_per_land;
    o["maj_on_water"]              = maj_on_water;
    o["min_on_water"]              = min_on_water;
    o["any_on_water"]              = any_on_water;
    o["turns"]                     = turns;
    o["turns_per_connected"]       = turns_per_connected;
    o["tiles"]                     = tiles;
    o["water"]                     = water;
    o["maj_forks"]                 = maj_forks;
    o["min_forks"]                 = min_forks;
    o["any_forks"]                 = any_forks;
    o["any_forks_per_connected"]   = any_forks_per_connected;
    o["maj_crosses"]               = maj_crosses;
    o["min_crosses"]               = min_crosses;
    o["any_crosses"]               = any_crosses;
    o["any_crosses_per_connected"] = any_crosses_per_connected;
    o["num_with_water"]            = num_with_water;
    o["num_without_water"]         = num_without_water;
    o["starts"]                    = starts;
    o["ends"]                      = ends;
    o["land_islands"]              = land_islands;
    o["water_islands"]             = water_islands;
    o["any_islands"]               = any_islands;
    string const out_filename      = format(
        "tools/auto-measure/sav-stats/rivers/generated/"
        "{}.data.json",
        mode_ );
    ofstream out( out_filename );
    CHECK( out.good(), "failed to open file {}", out_filename );
    out << rcl::emit_json( o );

    string const in_filename = format(
        "tools/auto-measure/sav-stats/rivers/empirical/"
        "{}.data.json",
        mode_ );
    UNWRAP_CHECK_T( rcl::doc const& empirical_doc,
                    rcl::parse_file( in_filename ) );
    cdr::table const& empirical = empirical_doc.top_tbl();

    {
      cdr::list const kDiffColumns = {
        "length_avg",
        "num_connected_per_shore",
        "num_connected_per_land",
        "any_per_land",
        "turns_per_connected",
        "any_forks_per_connected",
        "num_connected",
        "turns",
        "maj",
        "any",
        "maj_on_water",
        "any_on_water",
        "maj_forks",
        "any_forks",
        "land",
      };

      cdr::table diff;
      cdr::table& fail = diff["fail"].emplace<cdr::table>();
      cdr::table& good = diff["good"].emplace<cdr::table>();
      for( cdr::value const& col : kDiffColumns ) {
        string const& colstr = col.get<string>();
        UNWRAP_CONTINUE( double const l,
                         o[colstr].get_if<double>() );
        UNWRAP_CONTINUE( double const r,
                         empirical[colstr].get_if<double>() );
        double const ratio = l / r;
        if( abs( ratio - 1.0 ) < tolerance_ )
          good[colstr] = ratio;
        else
          fail[colstr] = ratio;
      }
      fail["__key_order"]            = kDiffColumns;
      good["__key_order"]            = kDiffColumns;
      string const diff_out_filename = format(
          "tools/auto-measure/sav-stats/rivers/generated/"
          "{}.diff.json",
          mode_ );
      ofstream diff_out( diff_out_filename );
      CHECK( diff_out.good() );
      diff_out << rcl::emit_json(
          diff, rcl::JsonEmitOptions{ .key_order_tag =
                                          "__key_order" } );
    }

    write_per_row_plot();

    write_length_plot();
  }

  fs::path const kGeneratedDir =
      "tools/auto-measure/sav-stats/rivers/generated";

  void write_per_row_plot() const {
    GnuPlotSettings const settings{
      .title   = format( "River Density (generated) ({}) [{}]",
                         mode_, maps_ ),
      .x_label = "Y (map row)",
      .y_label = "Count Per Map",
      .x_range = "1:70",
      .y_range = "0:10",
    };

    CsvData csv_data{
      .header =
          {
            "y",                      //
            "any-by-row",             //
            "min-by-row",             //
            "maj-by-row",             //
            "starts-by-row",          //
            "starts-by-row-adjusted", //
            "any-by-row-adjusted",    //
          },
      .rows = {},
    };

    auto const row_getter = []( int const y,
                                auto const& m ) -> double {
      auto const it = m.find( y );
      CHECK( it != m.end(), "failed to find row {} in map", y );
      return it->second;
    };

    for( int y = 1; y < map_sz_.h - 1; ++y ) {
      auto const Y = bind_front( row_getter, y );
      vector<string> row{
        /*y=*/to_string( y + 1 ),
        /*any-by-row=*/
        to_string( Y( any_by_row_ ) / double( maps_ ) ),
        /*min-by-row=*/
        to_string( Y( min_by_row_ ) / double( maps_ ) ),
        /*maj-by-row=*/
        to_string( Y( maj_by_row_ ) / double( maps_ ) ),
        /*starts-by-row=*/
        to_string( Y( starts_by_row_ ) / double( maps_ ) ),
        /*starts-by-row-adjusted=*/
        to_string( 100 * Y( starts_by_row_ ) /
                   Y( water_adjacent_to_land_by_row_ ) ),
        /*any-by-row-adjusted=*/
        to_string( 50 * Y( any_on_land_by_row_ ) /
                   Y( land_by_row_ ) ),
      };
      csv_data.rows.push_back( std::move( row ) );
    }

    generate_gnuplot( kGeneratedDir, format( "{}.rows", mode_ ),
                      settings, csv_data );
  }

  void write_length_plot() const {
    GnuPlotSettings const settings{
      .title =
          format( "River Length Histogram (generated) ({}) [{}]",
                  mode_, maps_ ),
      .x_label = "Length",
      .y_label = "Count Per Map",
      .x_range = "1:20",
      .y_range = "0:20",
    };

    CsvData csv_data{
      .header = { "length", "count" },
      .rows   = {},
    };

    for( int length = 1; length < ssize( lengths_ ); ++length ) {
      int const count            = lengths_[length];
      double const per_map_count = double( count ) / maps_;
      vector<string> row{ to_string( length ),
                          to_string( per_map_count ) };
      csv_data.rows.push_back( std::move( row ) );
    }

    generate_gnuplot( kGeneratedDir,
                      format( "{}.lengths", mode_ ), settings,
                      csv_data );
  }

 private:
  string const mode_;
  double const tolerance_;

  // These need to be reset on each map.
  int __segments = 0;
  map<point, int /*segment*/> __river_tile_segments_;

  size map_sz_ = {};

  int maps_  = 0;
  int tiles_ = 0;

  int land_                   = 0;
  int water_                  = 0;
  int water_adjacent_to_land_ = 0;
  map<int /*y*/, int /*count*/> water_adjacent_to_land_by_row_;
  map<int /*y*/, int /*count*/> land_by_row_;

  int maj_         = 0;
  int min_         = 0;
  int any_         = 0;
  int __any_       = 0;
  int any_squared_ = 0;

  int maj_on_water_ = 0;
  int min_on_water_ = 0;
  int any_on_water_ = 0;

  map<int /*y*/, int /*count*/> maj_by_row_;
  map<int /*y*/, int /*count*/> min_by_row_;
  map<int /*y*/, int /*count*/> any_by_row_;
  map<int /*y*/, int /*count*/> any_on_land_by_row_;

  int maj_forks_ = 0;
  int min_forks_ = 0;
  int any_forks_ = 0;

  int maj_crosses_ = 0;
  int min_crosses_ = 0;
  int any_crosses_ = 0;

  int num_connected_         = 0;
  int __num_connected_       = 0;
  int num_connected_squared_ = 0;
  int num_with_water_        = 0;
  int num_without_water_     = 0;

  vector<int> lengths_; // idx=length, value=count

  int starts_ = 0;
  int ends_   = 0;
  int turns_  = 0;
  map<int /*y*/, int /*count*/> starts_by_row_;

  int land_islands_  = 0;
  int water_islands_ = 0;
  int any_islands_   = 0;
};

/****************************************************************
** FormationsStatsCollector
*****************************************************************/
struct FormationsStatsCollector : IMapStatsCollector {
  FormationsStatsCollector( string const& mode );

 public: // IMapStatsCollector
  void collect( SSConst const& ss ) override;
  void summarize() override;
  void write() const override;

  void assign_segment( MapMatrix const& m,
                       e_terrain_formation const formation,
                       point const start, int const segment );

  point find_center( int segment, e_terrain_formation kind );

  void find_connected( MapMatrix const& m,
                       e_terrain_formation formation );

  [[nodiscard]] bool is_large_range( int const length );

  [[nodiscard]] bool ocean_adjacent( MapMatrix const& m,
                                     point const p );

  [[nodiscard]] bool ocean_adjacent_cardinal( MapMatrix const& m,
                                              point const p );

  string generated_dir() const {
    return "tools/auto-measure/sav-stats/overlays/generated";
  }

  string generated_file_path( string const& filename ) const {
    return format( "{}/{}", generated_dir(), filename );
  }

  string generated_json_path( string const& label ) const {
    return generated_file_path(
        format( "{}.{}.json", mode_, label ) );
  }

  void gnuplot( GnuPlotSettings const settings,
                CsvData const& csv_data,
                string const& label ) const {
    generate_gnuplot( generated_dir(),
                      format( "{}.{}", mode_, label ), settings,
                      csv_data );
  }

 private:
  void emit_data_file() const;
  void emit_inputs_file() const;

  inline static auto const FORMATION_ORDER_CLEARING = {
    e_terrain_formation::mountains, //
    e_terrain_formation::hills,     //
    e_terrain_formation::clearing,  //
  };

  inline static auto const BIOME_ORDERING = {
    e_biome::savannah,  //
    e_biome::grassland, //
    e_biome::tundra,    //
    e_biome::plains,    //
    e_biome::prairie,   //
    e_biome::desert,    //
    e_biome::swamp,     //
    e_biome::marsh,     //
    e_biome::arctic,    //
  };

  string const mode_;
  size map_sz_ = {};
  int land_    = 0;
  int maps_    = 0;
  int tiles_   = 0;

  int land_arctic_row_              = 0;
  int land_ocean_adjacent_          = 0;
  int land_ocean_adjacent_cardinal_ = 0;
  int land_non_mounds_              = 0;

  template<typename T>
  using M = enum_map<e_terrain_formation, T>;

  map<int /*row*/, int> land_by_row_;
  map<int /*col*/, int> land_by_col_;
  map<int /*row*/, int> land_non_mounds_by_row_;
  map<int /*col*/, int> land_non_mounds_by_col_;
  enum_map<e_biome, int> land_with_biome_;
  map<int /*y*/, enum_map<e_biome, int>> land_with_biome_by_row_;
  map<int /*x*/, enum_map<e_biome, int>> land_with_biome_by_col_;
  map<int /*y*/, enum_map<e_biome, int>>
      land_non_mounds_with_biome_by_row_;
  map<int /*x*/, enum_map<e_biome, int>>
      land_non_mounds_with_biome_by_col_;
  M<int> count_;
  int count_forest_ = 0;
  M<int> count_squared_;
  int count_rivers_on_land_ = 0;
  M<int> count_arctic_rows_;
  M<enum_map<e_biome, int>> count_with_biome_;
  M<map<int /*y*/, enum_map<e_biome, int>>>
      count_with_biome_by_row_;
  M<map<int /*x*/, enum_map<e_biome, int>>>
      count_with_biome_by_col_;
  M<map<int /*row*/, int>> count_by_row_;
  M<map<int /*col*/, int>> count_by_col_;
  // Note this includes singletons.
  M<int> num_ranges_;
  M<map<int /*length*/, int>> count_range_length_;
  M<int> count_range_centers_;
  M<map<int /*row*/, int>> count_range_centers_by_row_;
  M<map<int /*col*/, int>> count_range_centers_by_col_;
  M<int> count_ocean_adjacent_;
  M<int> count_ocean_adjacent_cardinal_;
  M<int> count_large_range_;
  // Count of tiles that are part of a large range that are adja-
  // cent to water.
  M<map<int /*row*/, int>> count_large_range_by_row_;
  // Count of tiles that are part of a large range that are adja-
  // cent to water.
  M<map<int /*col*/, int>> count_large_range_by_col_;
  // Count of tiles that are part of a large range that are adja-
  // cent to water.
  M<int> count_large_range_ocean_adjacent_;
  M<int> count_large_range_ocean_adjacent_cardinal_;
  int count_mountains_adjacent_to_hills_ = 0;
  int count_hills_adjacent_to_mountains_ = 0;
  struct PerMap {
    // This per-map count is kept so that we can compute std.
    // devi- ation of the densities.
    M<int> count;
    int count_forest = 0;
    M<int> segments;
    M<map<point /*tile*/, int>> tile_to_segment;
    M<map<int /*segment*/, int>> segment_to_length;
    M<map<int /*segment*/, vector<point>>> segment_to_tiles;
    // Note this includes singletons.
    M<int> num_ranges;
  };
  PerMap per_map_;
};

FormationsStatsCollector::FormationsStatsCollector(
    string const& mode )
  : mode_( mode ) {
  CHECK( !mode.empty() );
}

bool FormationsStatsCollector::is_large_range(
    int const length ) {
  return length >= 5;
}

bool FormationsStatsCollector::ocean_adjacent(
    MapMatrix const& m, point const p ) {
  bool has = false;
  on_surrounding( m, p, [&]( point, MapSquare const& adjacent ) {
    if( adjacent.surface == e_surface::water ) has = true;
  } );
  return has;
}

bool FormationsStatsCollector::ocean_adjacent_cardinal(
    MapMatrix const& m, point const p ) {
  bool has = false;
  on_surrounding_cardinal(
      m, p,
      [&]( point, MapSquare const& adjacent,
           e_cardinal_direction ) {
        if( adjacent.surface == e_surface::water ) has = true;
      } );
  return has;
}

void FormationsStatsCollector::assign_segment(
    MapMatrix const& m, e_terrain_formation const kind,
    point const start, int const segment ) {
  using enum e_surface;
  per_map_.tile_to_segment[kind][start] = segment;
  per_map_.segment_to_tiles[kind][segment].push_back( start );
  CHECK( m[start].surface != e_surface::water );
  on_surrounding_cardinal(
      m, start,
      [&]( point const p, MapSquare const& adjacent,
           e_cardinal_direction ) {
        bool const is_arctic_row =
            p.y == 0 || p.y == map_sz_.h - 1;
        if( is_arctic_row ) return;
        if( adjacent.surface == e_surface::water ) return;
        if( per_map_.tile_to_segment[kind].contains( p ) &&
            per_map_.tile_to_segment[kind][p] > 0 ) {
          CHECK( terrain_formation_for( adjacent ) == kind );
          CHECK( per_map_.tile_to_segment[kind][p] == segment );
          return;
        }
        if( terrain_formation_for( adjacent ) == kind ) {
          bool const is_surrounding_water =
              m[p].surface == e_surface::water;
          CHECK( !is_surrounding_water );
          assign_segment( m, kind, p, segment );
        }
      } );
}

point FormationsStatsCollector::find_center(
    int const segment, e_terrain_formation const kind ) {
  CHECK( per_map_.segment_to_tiles[kind].contains( segment ) );
  auto const& tiles = per_map_.segment_to_tiles[kind][segment];
  CHECK( !tiles.empty() );
  int x = 0;
  int y = 0;
  for( point const p : tiles ) {
    x = x + p.x;
    y = y + p.y;
  }
  x = static_cast<int>( floor( double( x ) / tiles.size() ) );
  y = static_cast<int>( floor( double( y ) / tiles.size() ) );
  return { .x = x, .y = y };
}

void FormationsStatsCollector::find_connected(
    MapMatrix const& m, e_terrain_formation const kind ) {
  for( auto const& [tile, segment] :
       per_map_.tile_to_segment[kind] ) {
    CHECK( terrain_formation_for( m[tile] ) == kind );
    if( segment == 0 ) {
      ++per_map_.segments[kind];
      assign_segment( m, kind, tile, per_map_.segments[kind] );
    }
  }

  map<int /*segment*/, int /*length*/> segment_length;
  on_all_tiles(
      m, [&]( point const tile, MapSquare const& center ) {
        if( center.surface == e_surface::water ) return;
        bool const is_arctic_row =
            tile.y == 0 || tile.y == map_sz_.h - 1;
        if( is_arctic_row ) return;
        if( terrain_formation_for( center ) != kind ) return;
        int const segment = per_map_.tile_to_segment[kind][tile];
        CHECK_GT( segment, 0 );
        ++segment_length[segment];
      } );

  int max_length = 0;
  for( int segment = 1; segment <= per_map_.segments[kind];
       ++segment ) {
    int const length = segment_length[segment];
    CHECK_GT( length, 0 );
    max_length = std::max( max_length, length );
    ++count_range_length_[kind][length];
    per_map_.segment_to_length[kind][segment] = length;
    ++count_range_centers_[kind];
    point const center = find_center( segment, kind );
    ++count_range_centers_by_row_[kind][center.y];
    ++count_range_centers_by_col_[kind][center.x];
  }

  num_ranges_[kind] += per_map_.segments[kind];
  per_map_.num_ranges[kind] = per_map_.segments[kind];

  on_all_tiles( m, [&]( point const tile,
                        MapSquare const& center ) {
    bool const is_arctic_row =
        tile.y == 0 || tile.y == map_sz_.h - 1;
    if( is_arctic_row ) return;
    if( center.surface == e_surface::water ) return;
    if( !per_map_.tile_to_segment[kind].contains( tile ) )
      return;
    int const segment = per_map_.tile_to_segment[kind][tile];
    CHECK( segment > 0 );
    int const length = per_map_.segment_to_length[kind][segment];
    if( !is_large_range( length ) ) return;
    // We have a tile on a large range.
    ++count_large_range_[kind];
    ++count_large_range_by_row_[kind][tile.y];
    ++count_large_range_by_col_[kind][tile.x];
    bool const has_ocean_adjacent = ocean_adjacent( m, tile );
    bool const has_ocean_adjacent_cardinal =
        ocean_adjacent_cardinal( m, tile );
    if( has_ocean_adjacent )
      ++count_large_range_ocean_adjacent_[kind];
    if( has_ocean_adjacent_cardinal )
      ++count_large_range_ocean_adjacent_cardinal_[kind];
  } );
}

void FormationsStatsCollector::collect( SSConst const& ss ) {
  auto const& m = ss.terrain.map_matrix();
  per_map_      = {};
  map_sz_       = m.size();
  ++maps_;

  using enum e_terrain_formation;

  on_all_tiles( m, [&]( point const tile,
                        MapSquare const& center ) {
    ++tiles_;
    auto const has_mountains = [&]( MapSquare const& square ) {
      return square.overlay == e_land_overlay::mountains;
    };
    auto const has_hills = [&]( MapSquare const& square ) {
      return square.overlay == e_land_overlay::hills;
    };
    auto const has_clearing = [&]( MapSquare const& square ) {
      return square.surface == e_surface::land &&
             square.overlay == nothing;
    };
    auto const has_forest = [&]( MapSquare const& square ) {
      return square.overlay == e_land_overlay::forest;
    };
    auto const has_river = [&]( MapSquare const& square ) {
      return square.river.has_value();
    };

    if( center.surface == e_surface::water ) return;
    ++land_;
    bool const is_arctic_row =
        tile.y == 0 || tile.y == map_sz_.h - 1;

    if( is_arctic_row ) {
      ++land_arctic_row_;
      if( has_mountains( center ) )
        ++count_arctic_rows_[mountains];
      if( has_hills( center ) ) ++count_arctic_rows_[hills];
      if( has_clearing( center ) )
        ++count_arctic_rows_[clearing];
      return;
    }

    bool const has_ocean_adjacent = ocean_adjacent( m, tile );
    bool const has_ocean_adjacent_cardinal =
        ocean_adjacent_cardinal( m, tile );

    ++land_by_row_[tile.y];
    ++land_by_col_[tile.x];
    if( has_ocean_adjacent ) ++land_ocean_adjacent_;
    if( has_ocean_adjacent_cardinal )
      ++land_ocean_adjacent_cardinal_;
    ++land_with_biome_[center.ground];
    ++land_with_biome_by_row_[tile.y][center.ground];
    ++land_with_biome_by_col_[tile.x][center.ground];
    if( !has_mountains( center ) && !has_hills( center ) ) {
      ++land_non_mounds_by_row_[tile.y];
      ++land_non_mounds_by_col_[tile.x];
      ++land_non_mounds_with_biome_by_row_[tile.y]
                                          [center.ground];
      ++land_non_mounds_with_biome_by_col_[tile.x]
                                          [center.ground];
    }

    bool has_hills_adjacent     = false;
    bool has_mountains_adjacent = false;
    on_surrounding_cardinal(
        m, tile,
        [&]( point const, MapSquare const& adjacent,
             e_cardinal_direction const ) {
          if( adjacent.surface == e_surface::water ) return;
          if( is_arctic_row ) return;
          if( has_mountains( adjacent ) )
            has_mountains_adjacent = true;
          if( has_hills( adjacent ) ) has_hills_adjacent = true;
        } );
    if( has_river( center ) ) ++count_rivers_on_land_;

    if( has_mountains( center ) ) {
      ++count_[mountains];
      ++per_map_.count[mountains];
      ++count_by_row_[mountains][tile.y];
      ++count_by_col_[mountains][tile.x];
      if( has_ocean_adjacent )
        ++count_ocean_adjacent_[mountains];
      if( has_ocean_adjacent_cardinal )
        ++count_ocean_adjacent_cardinal_[mountains];
      if( has_hills_adjacent )
        ++count_mountains_adjacent_to_hills_;
      per_map_.tile_to_segment[mountains][tile] = 0;
      ++count_with_biome_[mountains][center.ground];
      ++count_with_biome_by_row_[mountains][tile.y]
                                [center.ground];
      ++count_with_biome_by_col_[mountains][tile.x]
                                [center.ground];
    }

    if( has_hills( center ) ) {
      ++count_[hills];
      ++per_map_.count[hills];
      ++count_by_row_[hills][tile.y];
      ++count_by_col_[hills][tile.x];
      if( has_ocean_adjacent ) ++count_ocean_adjacent_[hills];
      if( has_ocean_adjacent_cardinal )
        ++count_ocean_adjacent_cardinal_[hills];
      if( has_mountains_adjacent )
        ++count_hills_adjacent_to_mountains_;
      per_map_.tile_to_segment[hills][tile] = 0;
      ++count_with_biome_[hills][center.ground];
      ++count_with_biome_by_row_[hills][tile.y][center.ground];
      ++count_with_biome_by_col_[hills][tile.x][center.ground];
    }

    if( has_forest( center ) ) {
      ++count_forest_;
      ++per_map_.count_forest;
    }

    bool const has_overlays = has_mountains( center ) ||
                              has_hills( center ) ||
                              has_forest( center );
    CHECK( has_clearing( center ) == !has_overlays );

    if( has_clearing( center ) ) {
      ++count_[clearing];
      ++per_map_.count[clearing];
      ++count_by_row_[clearing][tile.y];
      ++count_by_col_[clearing][tile.x];
      if( has_ocean_adjacent ) ++count_ocean_adjacent_[clearing];
      if( has_ocean_adjacent_cardinal )
        ++count_ocean_adjacent_cardinal_[clearing];
      per_map_.tile_to_segment[clearing][tile] = 0;
      ++count_with_biome_[clearing][center.ground];
      ++count_with_biome_by_row_[clearing][tile.y]
                                [center.ground];
      ++count_with_biome_by_col_[clearing][tile.x]
                                [center.ground];
    }

    if( !has_mountains( center ) && !has_hills( center ) )
      ++land_non_mounds_;
  } );

  find_connected( m, mountains );
  find_connected( m, hills );
  find_connected( m, clearing );

  count_squared_[mountains] +=
      per_map_.count[mountains] * per_map_.count[mountains];
  count_squared_[hills] +=
      per_map_.count[hills] * per_map_.count[hills];
  count_squared_[clearing] +=
      per_map_.count[clearing] * per_map_.count[clearing];
}

void FormationsStatsCollector::summarize() {}

void FormationsStatsCollector::emit_data_file() const {
  using enum e_terrain_formation;
  using namespace cdr::literals;
  using cdr::list;
  using cdr::table;

  double const maps = maps_;
  double const land = land_;

  auto const stddev = []( double const s1, double const s2,
                          double const denominator ) {
    return sqrt( s2 / denominator - pow( s1 / denominator, 2 ) );
  };

  list const DATA_KEY_ORDER = {
    "savs",                                        //
    "tiles",                                       //
    "land",                                        //
    "land_arctic_row",                             //
    "land_ocean_adjacent",                         //
    "land_ocean_adjacent_cardinal",                //
    "land_non_mounds",                             //
    "count",                                       //
    "count_forest",                                //
    "stddev",                                      //
    "density",                                     //
    "forest_density_non_mounds",                   //
    "count_hills_plus_land_rivers",                //
    "density_hills_plus_land_rivers",              //
    "count_arctic_rows",                           //
    "num_ranges",                                  //
    "num_ranges_1",                                //
    "num_ranges_1_per_land",                       //
    "num_ranges_per_land",                         //
    "count_range_centers",                         //
    "density_range_centers",                       //
    "count_ocean_adjacent",                        //
    "count_ocean_adjacent_cardinal",               //
    "density_ocean_adjacent",                      //
    "density_ocean_adjacent_cardinal",             //
    "count_large_range",                           //
    "count_large_range_ocean_adjacent",            //
    "count_large_range_ocean_adjacent_cardinal",   //
    "density_large_range",                         //
    "density_large_range_ocean_adjacent",          //
    "density_large_range_ocean_adjacent_cardinal", //
    "count_mountains_adjacent_to_hills",           //
    "count_hills_adjacent_to_mountains",           //
    "land_with_biome",                             //
    "count_with_biome",                            //
    "density_on_biome",                            //
  };

  list const FORMATION_ORDER_CLEARING_CDR = {
    "mountains", //
    "hills",     //
    "clearing",  //
  };

  list const BIOME_ORDERING_CDR = {
    "savannah",  //
    "grassland", //
    "tundra",    //
    "plains",    //
    "prairie",   //
    "desert",    //
    "swamp",     //
    "marsh",     //
    "arctic",    //
  };

  table o;
  o["__key_order"]         = DATA_KEY_ORDER;
  o["savs"]                = int( maps );
  o["tiles"]               = tiles_;
  o["land"]                = land_ / maps;
  o["land_arctic_row"]     = land_arctic_row_ / maps;
  o["land_ocean_adjacent"] = land_ocean_adjacent_ / maps;
  o["land_ocean_adjacent_cardinal"] =
      land_ocean_adjacent_cardinal_ / maps;
  o["land_non_mounds"] = land_non_mounds_ / maps;
  o["count"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["count"]["mountains"] = count_[mountains] / maps;
  o["count"]["hills"]     = count_[hills] / maps;
  o["count"]["clearing"]  = count_[clearing] / maps;
  o["count_forest"]       = count_forest_ / maps;
  o["stddev"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["stddev"]["mountains"] = stddev(
      count_[mountains], count_squared_[mountains], maps );
  o["stddev"]["hills"] =
      stddev( count_[hills], count_squared_[hills], maps );
  o["stddev"]["clearing"] =
      stddev( count_[clearing], count_squared_[clearing], maps );
  o["density"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["density"]["mountains"] = count_[mountains] / land;
  o["density"]["hills"]     = count_[hills] / land;
  o["density"]["clearing"]  = count_[clearing] / land;
  o["forest_density_non_mounds"] =
      count_forest_ / double( land_non_mounds_ );
  o["count_hills_plus_land_rivers"] =
      count_rivers_on_land_ + count_[hills];
  o["density_hills_plus_land_rivers"] =
      ( count_rivers_on_land_ + count_[hills] ) / land;
  o["count_arctic_rows"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["count_arctic_rows"]["mountains"] =
      count_arctic_rows_[mountains] / maps;
  o["count_arctic_rows"]["hills"] =
      count_arctic_rows_[hills] / maps;
  o["count_arctic_rows"]["clearing"] =
      count_arctic_rows_[clearing] / maps;
  o["num_ranges"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["num_ranges"]["mountains"] = num_ranges_[mountains] / maps;
  o["num_ranges"]["hills"]     = num_ranges_[hills] / maps;
  o["num_ranges"]["clearing"]  = num_ranges_[clearing] / maps;
  o["num_ranges_1"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["num_ranges_1"]["mountains"] =
      lookup( count_range_length_[mountains], 1 ).value_or( 0 ) /
      maps;
  o["num_ranges_1"]["hills"] =
      lookup( count_range_length_[hills], 1 ).value_or( 0 ) /
      maps;
  o["num_ranges_1"]["clearing"] =
      lookup( count_range_length_[clearing], 1 ).value_or( 0 ) /
      maps;
  o["num_ranges_1_per_land"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["num_ranges_1_per_land"]["mountains"] =
      lookup( count_range_length_[mountains], 1 ).value_or( 0 ) /
      land;
  o["num_ranges_1_per_land"]["hills"] =
      lookup( count_range_length_[hills], 1 ).value_or( 0 ) /
      land;
  o["num_ranges_1_per_land"]["clearing"] =
      lookup( count_range_length_[clearing], 1 ).value_or( 0 ) /
      land;
  o["num_ranges_per_land"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["num_ranges_per_land"]["mountains"] =
      num_ranges_[mountains] / land;
  o["num_ranges_per_land"]["hills"] = num_ranges_[hills] / land;
  o["num_ranges_per_land"]["clearing"] =
      num_ranges_[clearing] / land;
  o["count_range_centers"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["count_range_centers"]["mountains"] =
      count_range_centers_[mountains] / maps;
  o["count_range_centers"]["hills"] =
      count_range_centers_[hills] / maps;
  o["count_range_centers"]["clearing"] =
      count_range_centers_[clearing] / maps;
  o["density_range_centers"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["density_range_centers"]["mountains"] =
      count_range_centers_[mountains] / land;
  o["density_range_centers"]["hills"] =
      count_range_centers_[hills] / land;
  o["density_range_centers"]["clearing"] =
      count_range_centers_[clearing] / land;
  o["count_ocean_adjacent"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["count_ocean_adjacent"]["mountains"] =
      count_ocean_adjacent_[mountains] / maps;
  o["count_ocean_adjacent"]["hills"] =
      count_ocean_adjacent_[hills] / maps;
  o["count_ocean_adjacent"]["clearing"] =
      count_ocean_adjacent_[clearing] / maps;
  o["count_ocean_adjacent_cardinal"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["count_ocean_adjacent_cardinal"]["mountains"] =
      count_ocean_adjacent_cardinal_[mountains] / maps;
  o["count_ocean_adjacent_cardinal"]["hills"] =
      count_ocean_adjacent_cardinal_[hills] / maps;
  o["count_ocean_adjacent_cardinal"]["clearing"] =
      count_ocean_adjacent_cardinal_[clearing] / maps;
  o["density_ocean_adjacent"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["density_ocean_adjacent"]["mountains"] =
      count_ocean_adjacent_[mountains] /
      double( land_ocean_adjacent_ );
  o["density_ocean_adjacent"]["hills"] =
      count_ocean_adjacent_[hills] /
      double( land_ocean_adjacent_ );
  o["density_ocean_adjacent"]["clearing"] =
      count_ocean_adjacent_[clearing] /
      double( land_ocean_adjacent_ );
  o["density_ocean_adjacent_cardinal"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["density_ocean_adjacent_cardinal"]["mountains"] =
      count_ocean_adjacent_cardinal_[mountains] /
      double( land_ocean_adjacent_cardinal_ );
  o["density_ocean_adjacent_cardinal"]["hills"] =
      count_ocean_adjacent_cardinal_[hills] /
      double( land_ocean_adjacent_cardinal_ );
  o["density_ocean_adjacent_cardinal"]["clearing"] =
      count_ocean_adjacent_cardinal_[clearing] /
      double( land_ocean_adjacent_cardinal_ );
  o["count_large_range"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["count_large_range"]["mountains"] =
      count_large_range_[mountains] / maps;
  o["count_large_range"]["hills"] =
      count_large_range_[hills] / maps;
  o["count_large_range"]["clearing"] =
      count_large_range_[clearing] / maps;
  o["count_large_range_ocean_adjacent"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["count_large_range_ocean_adjacent"]["mountains"] =
      count_large_range_ocean_adjacent_[mountains] / maps;
  o["count_large_range_ocean_adjacent"]["hills"] =
      count_large_range_ocean_adjacent_[hills] / maps;
  o["count_large_range_ocean_adjacent"]["clearing"] =
      count_large_range_ocean_adjacent_[clearing] / maps;
  o["count_large_range_ocean_adjacent_cardinal"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["count_large_range_ocean_adjacent_cardinal"]["mountains"] =
      count_large_range_ocean_adjacent_cardinal_[mountains] /
      maps;
  o["count_large_range_ocean_adjacent_cardinal"]["hills"] =
      count_large_range_ocean_adjacent_cardinal_[hills] / maps;
  o["count_large_range_ocean_adjacent_cardinal"]["clearing"] =
      count_large_range_ocean_adjacent_cardinal_[clearing] /
      maps;
  o["density_large_range"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  o["density_large_range"]["mountains"] =
      count_large_range_[mountains] / land;
  o["density_large_range"]["hills"] =
      count_large_range_[hills] / land;
  o["density_large_range"]["clearing"] =
      count_large_range_[clearing] / land;
  o["density_large_range_ocean_adjacent"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["density_large_range_ocean_adjacent"]["mountains"] =
      count_large_range_ocean_adjacent_[mountains] /
      double( land_ocean_adjacent_ );
  o["density_large_range_ocean_adjacent"]["hills"] =
      count_large_range_ocean_adjacent_[hills] /
      double( land_ocean_adjacent_ );
  o["density_large_range_ocean_adjacent"]["clearing"] =
      count_large_range_ocean_adjacent_[clearing] /
      double( land_ocean_adjacent_ );
  o["density_large_range_ocean_adjacent_cardinal"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_CDR,
  };
  o["density_large_range_ocean_adjacent_cardinal"]["mountains"] =
      count_large_range_ocean_adjacent_cardinal_[mountains] /
      double( land_ocean_adjacent_cardinal_ );
  o["density_large_range_ocean_adjacent_cardinal"]["hills"] =
      count_large_range_ocean_adjacent_cardinal_[hills] /
      double( land_ocean_adjacent_cardinal_ );
  o["density_large_range_ocean_adjacent_cardinal"]["clearing"] =
      count_large_range_ocean_adjacent_cardinal_[clearing] /
      double( land_ocean_adjacent_cardinal_ );
  o["count_mountains_adjacent_to_hills"] =
      count_mountains_adjacent_to_hills_ / maps;
  o["count_hills_adjacent_to_mountains"] =
      count_hills_adjacent_to_mountains_ / maps;

  o["land_with_biome"] =
      table{ "__key_order"_key = BIOME_ORDERING_CDR };
  for( e_biome const biome : BIOME_ORDERING ) {
    auto const& biome_str           = base::to_str( biome );
    o["land_with_biome"][biome_str] = land_with_biome_[biome];
  }

  o["count_with_biome"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  for( e_terrain_formation const kind :
       FORMATION_ORDER_CLEARING ) {
    auto const& kind_str = base::to_str( kind );
    o["count_with_biome"][kind_str] =
        table{ "__key_order"_key = BIOME_ORDERING_CDR };
    for( e_biome const biome : BIOME_ORDERING ) {
      auto const& biome_str = base::to_str( biome );
      o["count_with_biome"][kind_str][biome_str] =
          count_with_biome_[kind][biome];
    }
  }

  o["density_on_biome"] =
      table{ "__key_order"_key = FORMATION_ORDER_CLEARING_CDR };
  for( e_terrain_formation const kind :
       FORMATION_ORDER_CLEARING ) {
    auto const& kind_str = base::to_str( kind );
    o["density_on_biome"][kind_str] =
        table{ "__key_order"_key = BIOME_ORDERING_CDR };
    for( e_biome const biome : BIOME_ORDERING ) {
      auto const& biome_str = base::to_str( biome );
      if( land_with_biome_[biome] > 0 )
        o["density_on_biome"][kind_str][biome_str] =
            count_with_biome_[kind][biome] /
            double( land_with_biome_[biome] );
      else
        o["density_on_biome"][kind_str][biome_str] = 0;
    }
  }

  string const out_filename = generated_json_path( "data" );
  ofstream out( out_filename );
  CHECK( out.good(), "failed to generate file {}",
         out_filename );
  out << rcl::emit_json( o, rcl::JsonEmitOptions{
                              .key_order_tag = "__key_order" } );
}

void FormationsStatsCollector::emit_inputs_file() const {
  using enum e_terrain_formation;
  using namespace cdr::literals;
  using cdr::list;
  using cdr::table;

  list const DATA_KEY_ORDER = {
    "density_on_biome", //
  };

  list const FORMATION_ORDER_CLEARING_NM_CDR = {
    "mountains",   //
    "hills",       //
    "clearing-nm", //
  };

  list const BIOME_ORDERING_CDR = {
    "savannah",  //
    "grassland", //
    "tundra",    //
    "plains",    //
    "prairie",   //
    "desert",    //
    "swamp",     //
    "marsh",     //
    "arctic",    //
  };

  table o;
  o["__key_order"] = DATA_KEY_ORDER;

  o["density_on_biome"] = table{
    "__key_order"_key = FORMATION_ORDER_CLEARING_NM_CDR };

  string const out_filename = generated_json_path( "inputs" );
  ofstream out( out_filename );
  CHECK( out.good() );
  out << rcl::emit_json( o, rcl::JsonEmitOptions{
                              .key_order_tag = "__key_order" } );
}

void FormationsStatsCollector::write() const {
  using enum e_terrain_formation;

  emit_data_file();
  emit_inputs_file();

  double const maps = maps_;

  {
    GnuPlotSettings const settings{
      .title =
          format( "Range Length Histogram (generated) ({}) [{}]",
                  mode_, maps_ ),
      .x_label = "Length (cardinal adjacent)",
      .y_label = "Frequency",
      .x_range = "1:30",
      .y_range = "-20:0",
    };

    CsvData csv_data{
      .header = { "length", "mountains", "hills", "clearing" },
      .rows   = {},
    };

    int max_length   = 0;
    int total_ranges = 0;
    for( e_terrain_formation const kind :
         FORMATION_ORDER_CLEARING ) {
      total_ranges += num_ranges_[kind];
      for( auto const& [length, count] :
           count_range_length_[kind] )
        if( count > 0 )
          max_length = std::max( max_length, length );
    }
    M<double> length_1_val;
    length_1_val[mountains] = 1;
    length_1_val[hills]     = 1;
    length_1_val[clearing]  = 1;
    for( int i = 1; i <= max_length; ++i ) {
      vector<string> row{
        /*length=*/to_string( i ),
        /*mountains=*/"",
        /*hills=*/"",
        /*clearing=*/"",
      };
      double mountains_value =
          log( lookup( count_range_length_[mountains], i )
                   .value_or( 1 ) /
               double( total_ranges ) );
      double hills_value = log(
          lookup( count_range_length_[hills], i ).value_or( 1 ) /
          double( total_ranges ) );
      double clearing_value =
          log( lookup( count_range_length_[clearing], i )
                   .value_or( 1 ) /
               double( total_ranges ) );
      if( i == 1 ) {
        length_1_val[mountains] = mountains_value;
        length_1_val[hills]     = hills_value;
        length_1_val[clearing]  = clearing_value;
      }
      mountains_value =
          mountains_value - length_1_val[mountains];
      hills_value    = hills_value - length_1_val[hills];
      clearing_value = clearing_value - length_1_val[clearing];
      row[1]         = to_string( mountains_value );
      row[2]         = to_string( hills_value );
      row[3]         = to_string( clearing_value );
      csv_data.rows.push_back( std::move( row ) );
    }

    gnuplot( settings, csv_data, "lengths" );
  }

  {
    GnuPlotSettings const settings{
      .title =
          format( "Row Based Densities (generated) ({}) [{}]",
                  mode_, maps_ ),
      .x_label = "Y (row)",
      .y_label = "Density",
      .x_range = "1:70",
      .y_range = "0:.2",
    };

    CsvData csv_data{
      .header = { "y", "mountains", "hills", "clearing-nm" },
      .rows   = {},
    };

    for( int y = 1; y < map_sz_.h - 1; ++y ) {
      vector<string> row{
        /*y=*/to_string( y + 1 ),
        /*mountains=*/"",
        /*hills=*/"",
        /*clearing=*/"",
      };
      double const mountains_value =
          lookup( count_by_row_[mountains], y ).value_or( 0 ) /
          double( lookup( land_by_row_, y ).value_or( 0 ) );
      double const hills_value =
          lookup( count_by_row_[hills], y ).value_or( 0 ) /
          double( lookup( land_by_row_, y ).value_or( 0 ) );
      double const clearing_value =
          lookup( count_by_row_[clearing], y ).value_or( 0 ) /
          double( lookup( land_non_mounds_by_row_, y )
                      .value_or( 0 ) );
      row[1] = to_string( mountains_value );
      row[2] = to_string( hills_value );
      row[3] = to_string( clearing_value );
      csv_data.rows.push_back( std::move( row ) );
    }

    gnuplot( settings, csv_data, "rows.any" );
  }

  {
    GnuPlotSettings const settings{
      .title =
          format( "Column Based Densities (generated) ({}) [{}]",
                  mode_, maps_ ),
      .x_label = "X (column)",
      .y_label = "Density",
      .x_range = "1:56",
      .y_range = "0:.2",
    };

    CsvData csv_data{
      .header = { "x", "mountains", "hills", "clearing-nm" },
      .rows   = {},
    };

    for( int x = 0; x < map_sz_.w; ++x ) {
      vector<string> row{
        /*x=*/to_string( x + 1 ),
        /*mountains=*/"",
        /*hills=*/"",
        /*clearing=*/"",
      };
      double const mountains_value =
          lookup( count_by_col_[mountains], x ).value_or( 0 ) /
          double( lookup( land_by_col_, x ).value_or( 0 ) );
      double const hills_value =
          lookup( count_by_col_[hills], x ).value_or( 0 ) /
          double( lookup( land_by_col_, x ).value_or( 0 ) );
      double const clearing_value =
          lookup( count_by_col_[clearing], x ).value_or( 0 ) /
          double( lookup( land_non_mounds_by_col_, x )
                      .value_or( 0 ) );
      row[1] = to_string( mountains_value );
      row[2] = to_string( hills_value );
      row[3] = to_string( clearing_value );
      csv_data.rows.push_back( std::move( row ) );
    }

    gnuplot( settings, csv_data, "cols.any" );
  }

  {
    GnuPlotSettings const settings{
      .title   = format( "Row Based Range Center Densities "
                         "(generated) ({}) [{}]",
                         mode_, maps_ ),
      .x_label = "Y (row)",
      .y_label = "Density",
      .x_range = "1:70",
      .y_range = "0:.1",
    };

    CsvData csv_data{
      .header = { "y", "mountains", "hills", "clearing-nm" },
      .rows   = {},
    };

    for( int y = 1; y < map_sz_.h - 1; ++y ) {
      vector<string> row{
        /*y=*/to_string( y + 1 ),
        /*mountains=*/"",
        /*hills=*/"",
        /*clearing=*/"",
      };
      double const mountains_value =
          lookup( count_range_centers_by_row_[mountains], y )
              .value_or( 0 ) /
          double( lookup( land_by_row_, y ).value_or( 0 ) );
      double const hills_value =
          lookup( count_range_centers_by_row_[hills], y )
              .value_or( 0 ) /
          double( lookup( land_by_row_, y ).value_or( 0 ) );
      double const clearing_value =
          lookup( count_range_centers_by_row_[clearing], y )
              .value_or( 0 ) /
          double( lookup( land_non_mounds_by_row_, y )
                      .value_or( 0 ) );
      row[1] = to_string( mountains_value );
      row[2] = to_string( hills_value );
      row[3] = to_string( clearing_value );
      csv_data.rows.push_back( std::move( row ) );
    }

    gnuplot( settings, csv_data, "rows.centers" );
  }

  {
    GnuPlotSettings const settings{
      .title   = format( "Column Based Range Center Densities "
                         "(generated) ({}) [{}]",
                         mode_, maps_ ),
      .x_label = "X (column)",
      .y_label = "Density",
      .x_range = "1:56",
      .y_range = "0:.1",
    };

    CsvData csv_data{
      .header = { "x", "mountains", "hills", "clearing-nm" },
      .rows   = {},
    };

    for( int x = 0; x < map_sz_.w; ++x ) {
      vector<string> row{
        /*x=*/to_string( x + 1 ),
        /*mountains=*/"",
        /*hills=*/"",
        /*clearing=*/"",
      };
      double const mountains_value =
          lookup( count_range_centers_by_col_[mountains], x )
              .value_or( 0 ) /
          double( lookup( land_by_col_, x ).value_or( 0 ) );
      double const hills_value =
          lookup( count_range_centers_by_col_[hills], x )
              .value_or( 0 ) /
          double( lookup( land_by_col_, x ).value_or( 0 ) );
      double const clearing_value =
          lookup( count_range_centers_by_col_[clearing], x )
              .value_or( 0 ) /
          double( lookup( land_non_mounds_by_col_, x )
                      .value_or( 0 ) );
      row[1] = to_string( mountains_value );
      row[2] = to_string( hills_value );
      row[3] = to_string( clearing_value );
      csv_data.rows.push_back( std::move( row ) );
    }

    gnuplot( settings, csv_data, "cols.centers" );
  }

  {
    GnuPlotSettings const settings{
      .title = format(
          "Row Based Large Densities (generated) ({}) [{}]",
          mode_, maps_ ),
      .x_label = "Y (row)",
      .y_label = "Density",
      .x_range = "1:70",
      .y_range = "0:.005",
    };

    CsvData csv_data{
      .header = { "y", "mountains/10", "hills",
                  "clearing-nm/20" },
      .rows   = {},
    };

    for( int y = 1; y < map_sz_.h - 1; ++y ) {
      vector<string> row{
        /*y=*/to_string( y + 1 ),
        /*mountains=*/"",
        /*hills=*/"",
        /*clearing=*/"",
      };
      double const mountains_value =
          lookup( count_large_range_by_row_[mountains], y )
              .value_or( 0 ) /
          double( lookup( land_by_row_, y ).value_or( 0 ) ) / 10;
      double const hills_value =
          lookup( count_large_range_by_row_[hills], y )
              .value_or( 0 ) /
          double( lookup( land_by_row_, y ).value_or( 0 ) );
      double const clearing_value =
          lookup( count_large_range_by_row_[clearing], y )
              .value_or( 0 ) /
          double( lookup( land_non_mounds_by_row_, y )
                      .value_or( 0 ) ) /
          20;
      row[1] = to_string( mountains_value );
      row[2] = to_string( hills_value );
      row[3] = to_string( clearing_value );
      csv_data.rows.push_back( std::move( row ) );
    }

    gnuplot( settings, csv_data, "rows.large" );
  }

  {
    GnuPlotSettings const settings{
      .title = format(
          "Column Based Large Densities (generated) ({}) [{}]",
          mode_, maps_ ),
      .x_label = "X (column)",
      .y_label = "Density",
      .x_range = "1:56",
      .y_range = "0:.005",
    };

    CsvData csv_data{
      .header = { "x", "mountains/10", "hills",
                  "clearing-nm/20" },
      .rows   = {},
    };

    for( int x = 0; x < map_sz_.w; ++x ) {
      vector<string> row{
        /*x=*/to_string( x + 1 ),
        /*mountains=*/"",
        /*hills=*/"",
        /*clearing=*/"",
      };
      double const mountains_value =
          lookup( count_large_range_by_col_[mountains], x )
              .value_or( 0 ) /
          double( lookup( land_by_col_, x ).value_or( 0 ) ) / 10;
      double const hills_value =
          lookup( count_large_range_by_col_[hills], x )
              .value_or( 0 ) /
          double( lookup( land_by_col_, x ).value_or( 0 ) );
      double const clearing_value =
          lookup( count_large_range_by_col_[clearing], x )
              .value_or( 0 ) /
          double( lookup( land_non_mounds_by_col_, x )
                      .value_or( 0 ) ) /
          20;
      row[1] = to_string( mountains_value );
      row[2] = to_string( hills_value );
      row[3] = to_string( clearing_value );
      csv_data.rows.push_back( std::move( row ) );
    }

    gnuplot( settings, csv_data, "cols.large" );
  }

  for( auto const type : enum_values<e_terrain_formation> ) {
    string const type_name =
        base::capitalize_initials( base::to_str( type ) );
    double const top_count = [&] {
      switch( type ) {
        case e_terrain_formation::clearing:
          return 1.5;
        case e_terrain_formation::hills:
          return 1.5;
        case e_terrain_formation::mountains:
          return 1.5;
      }
    }();
    double const top_density = [&] {
      switch( type ) {
        case e_terrain_formation::clearing:
          return .25;
        case e_terrain_formation::hills:
          return .25;
        case e_terrain_formation::mountains:
          return .25;
      }
    }();
    {
      GnuPlotSettings const settings{
        .title =
            format( "{} on Biome by Row (generated) ({}) [{}]",
                    type_name, mode_, maps_ ),
        .x_label = "Y (row)",
        .y_label = "Count per Row",
        .x_range = "1:70",
        .y_range = format( "0:{}", top_count ),
      };

      CsvData csv_data{
        .header = { "y" },
        .rows   = {},
      };
      for( e_biome const biome : BIOME_ORDERING )
        csv_data.header.push_back( base::to_str( biome ) );

      for( int y = 0; y < map_sz_.h; ++y ) {
        vector<string> row{ /*y=*/to_string( y + 1 ) };
        auto const biomes =
            lookup( count_with_biome_by_row_[type], y );
        if( !biomes.has_value() ) {
          for( e_biome const _ : BIOME_ORDERING )
            row.push_back( to_string( 0 ) );
          csv_data.rows.push_back( std::move( row ) );
          continue;
        }
        for( e_biome const biome : BIOME_ORDERING )
          row.push_back(
              to_string( ( *biomes )[biome] / maps ) );
        csv_data.rows.push_back( std::move( row ) );
      }

      gnuplot( settings, csv_data,
               format( "biome.counts.rows.{}", type ) );
    }
    {
      GnuPlotSettings const settings{
        .title = format(
            "{} on Biome by Column (generated) ({}) [{}]",
            type_name, mode_, maps_ ),
        .x_label = "X (column)",
        .y_label = "Count per Column",
        .x_range = "1:56",
        .y_range = format( "0:{}", top_count ),
      };

      CsvData csv_data{
        .header = { "x" },
        .rows   = {},
      };
      for( e_biome const biome : BIOME_ORDERING )
        csv_data.header.push_back( base::to_str( biome ) );

      for( int x = 0; x < map_sz_.w; ++x ) {
        vector<string> row{ /*x=*/to_string( x + 1 ) };
        auto const biomes =
            lookup( count_with_biome_by_col_[type], x );
        if( !biomes.has_value() ) {
          for( e_biome const _ : BIOME_ORDERING )
            row.push_back( to_string( 0 ) );
          csv_data.rows.push_back( std::move( row ) );
          continue;
        }
        for( e_biome const biome : BIOME_ORDERING )
          row.push_back(
              to_string( ( *biomes )[biome] / maps ) );
        csv_data.rows.push_back( std::move( row ) );
      }

      gnuplot( settings, csv_data,
               format( "biome.counts.cols.{}", type ) );
    }
    {
      GnuPlotSettings const settings{
        .title = format(
            "{} Density on Biome by Row (generated) ({}) [{}]",
            type_name, mode_, maps_ ),
        .x_label = "Y (row)",
        .y_label = "Density",
        .x_range = "1:70",
        .y_range = format( "0:{}", top_density ),
      };

      CsvData csv_data{
        .header = { "y" },
        .rows   = {},
      };
      for( e_biome const biome : BIOME_ORDERING )
        csv_data.header.push_back( base::to_str( biome ) );

      for( int y = 0; y < map_sz_.h; ++y ) {
        vector<string> row{ /*y=*/to_string( y + 1 ) };
        SCOPE_EXIT {
          csv_data.rows.push_back( std::move( row ) );
        };
        auto const land =
            ( type == clearing )
                ? lookup( land_non_mounds_with_biome_by_row_, y )
                : lookup( land_with_biome_by_row_, y );
        auto const biomes =
            lookup( count_with_biome_by_row_[type], y );
        if( !land.has_value() ) goto skip;
        if( !biomes.has_value() ) goto skip;
        for( e_biome const biome : BIOME_ORDERING ) {
          if( ( *land )[biome] == 0 ) {
            row.push_back( to_string( 0 ) );
            continue;
          }
          double const val =
              ( *biomes )[biome] / double( ( *land )[biome] );
          row.push_back( to_string( val ) );
        }
        continue;
      skip:
        for( e_biome const _ : BIOME_ORDERING )
          row.push_back( to_string( 0 ) );
      }

      string const type_name = ( type == clearing )
                                   ? "clearing-nm"
                                   : base::to_str( type );
      gnuplot( settings, csv_data,
               format( "biome.density.rows.{}", type_name ) );
    }
    {
      GnuPlotSettings const settings{
        .title   = format( "{} Density on Biome by Column "
                           "(generated) ({}) [{}]",
                           type_name, mode_, maps_ ),
        .x_label = "X (column)",
        .y_label = "Density",
        .x_range = "1:56",
        .y_range = format( "0:{}", top_density ),
      };

      CsvData csv_data{
        .header = { "x" },
        .rows   = {},
      };
      for( e_biome const biome : BIOME_ORDERING )
        csv_data.header.push_back( base::to_str( biome ) );

      for( int x = 0; x < map_sz_.w; ++x ) {
        vector<string> row{ /*y=*/to_string( x + 1 ) };
        SCOPE_EXIT {
          csv_data.rows.push_back( std::move( row ) );
        };
        auto const land =
            ( type == clearing )
                ? lookup( land_non_mounds_with_biome_by_col_, x )
                : lookup( land_with_biome_by_col_, x );
        auto const biomes =
            lookup( count_with_biome_by_col_[type], x );
        if( !land.has_value() ) goto skip2;
        if( !biomes.has_value() ) goto skip2;
        for( e_biome const biome : BIOME_ORDERING ) {
          if( ( *land )[biome] == 0 ) {
            row.push_back( to_string( 0 ) );
            continue;
          }
          double const val =
              ( *biomes )[biome] / double( ( *land )[biome] );
          row.push_back( to_string( val ) );
        }
        continue;
      skip2:
        for( e_biome const _ : BIOME_ORDERING )
          row.push_back( to_string( 0 ) );
      }

      string const type_name = ( type == clearing )
                                   ? "clearing-nm"
                                   : base::to_str( type );
      gnuplot( settings, csv_data,
               format( "biome.density.cols.{}", type_name ) );
    }
  }
}

/****************************************************************
** LandDensityStatsCollector
*****************************************************************/
struct LandDensityStatsCollector : IMapStatsCollector {
  LandDensityStatsCollector( string const& stem )
    : stem_( stem ) {
    CHECK( !stem_.empty() );
  }

  void collect( SSConst const& ss ) override {
    auto const& m = ss.terrain.map_matrix();
    map_sz_       = m.size();
    ++maps_total_;
    on_all_tiles(
        m, [&]( point const tile, MapSquare const& square ) {
          land_count_x_[tile.x];
          land_count_y_[tile.y];
          if( square.surface == e_surface::water ) return;
          bool const arctic_row =
              tile.y == 0 || tile.y == map_sz_.h - 1;
          if( !arctic_row ) {
            ++land_total_;
            ++land_count_x_[tile.x];
            ++land_count_y_[tile.y];
          }
        } );
  }

  void summarize() override {}

  void write() const override {
    fs::path const kGeneratedDir =
        "tools/auto-measure/sav-stats/land-density/generated";
    GnuPlotSettings const settings{
      .title =
          format( "Spatial Land Density (generated) ({}) [{}]",
                  stem_, maps_total_ ),
      .x_label = "X or Y coordinate",
      .y_label = "Density",
      .x_range = "0:1.0",
      .y_range = "0:1.0",
    };
    CsvData csv_data{
      .header = { "coordinate", "x", "y", "overall" },
      .rows   = {} };
    for( auto const gt : kGroundTypes )
      csv_data.header.push_back( base::to_str( gt ) );
    // NOTE: subtract two because we did not include the arctic
    // rows when collecting land.
    double const density =
        land_total_ / ( double( map_sz_.w ) * ( map_sz_.h - 2 ) *
                        maps_total_ );
    for( double p = 0; p < 1; p += .001 ) {
      vector<string> row{ /*y=*/to_string( p ) };
      int const x = int( floor( p * map_sz_.w ) );
      int const y = int( floor( p * map_sz_.h ) );
      CHECK( x >= 0 );
      CHECK( y >= 0 );
      CHECK( x < map_sz_.w );
      CHECK( y < map_sz_.h );
      UNWRAP_CHECK_T( int const count_x,
                      lookup( land_count_x_, x ) );
      UNWRAP_CHECK_T( int const count_y,
                      lookup( land_count_y_, y ) );
      double const density_x =
          count_x / ( double( map_sz_.h - 2 ) * maps_total_ );
      double const density_y =
          count_y / ( double( map_sz_.w ) * maps_total_ );
      row.push_back( to_string( density_x ) );
      row.push_back( to_string( density_y ) );
      row.push_back( to_string( density ) );
      csv_data.rows.push_back( std::move( row ) );
    }
    generate_gnuplot( kGeneratedDir, stem_, settings, csv_data );
  }

 private:
  string stem_;
  size map_sz_ = {};
  map<int, int> land_count_x_;
  map<int, int> land_count_y_;
  int land_total_ = 0;
  int maps_total_ = 0;
};

/****************************************************************
** NativeStatsCollector
*****************************************************************/
struct NativeStatsCollector : IMapStatsCollector {
  NativeStatsCollector( string const& stem ) : stem_( stem ) {
    CHECK( !stem_.empty() );
  }

  string generated_dir() const {
    return "tools/auto-measure/sav-stats/natives/generated";
  }

  string generated_file_path( string const& filename ) const {
    return format( "{}/{}", generated_dir(), filename );
  }

  string generated_json_path( string const& label ) const {
    return generated_file_path(
        format( "{}.{}.json", stem_, label ) );
  }

  void collect( SSConst const& ss ) override {
    auto const& m = ss.terrain.map_matrix();
    map_sz_       = m.size();
    ++maps_;
    __settlement_count_per_tribe_         = {};
    __capital_settlement_count_per_tribe_ = {};

    on_all_tiles(
        m, [&]( point const, MapSquare const& ) { ++tiles_; } );

    for( auto const& [dwelling_id, state] :
         ss.natives.dwellings_all() ) {
      Dwelling const& dwelling = state.dwelling;
      point const loc          = state.ownership.location;
      e_tribe const tribe_type = state.ownership.tribe;
      int const x              = loc.x;

      ++settlement_count_;
      ++settlement_count_per_col_[x];
      ++settlement_count_per_col_per_tribe_[tribe_type][x];
      ++__settlement_count_per_tribe_[tribe_type];
      ++settlement_count_per_tribe_[tribe_type];

      if( dwelling.is_capital ) {
        ++capital_settlement_count_;
        ++capital_settlement_count_per_col_[x];
        ++capital_settlement_count_per_col_per_tribe_[tribe_type]
                                                     [x];
        ++__capital_settlement_count_per_tribe_[tribe_type];
        ++capital_settlement_count_per_tribe_[tribe_type];
      }
    }

    for( e_tribe const tribe_type : enum_values<e_tribe> ) {
      settlement_count_per_tribe_squared_[tribe_type] +=
          __settlement_count_per_tribe_[tribe_type] *
          __settlement_count_per_tribe_[tribe_type];
      capital_settlement_count_per_tribe_squared_[tribe_type] +=
          __capital_settlement_count_per_tribe_[tribe_type] *
          __capital_settlement_count_per_tribe_[tribe_type];
    }
  }

  void summarize() override {}

  void emit_data_file() const {
    using cdr::list;
    using cdr::table;

    double const maps                   = maps_;
    [[maybe_unused]] double const tiles = tiles_;

    auto const stddev = []( double const s1, double const s2,
                            double const denominator ) {
      return sqrt( s2 / denominator -
                   pow( s1 / denominator, 2 ) );
    };

    list const DATA_KEY_ORDER = {
      "savs",                                      //
      "tiles",                                     //
      "settlement_count",                          //
      "settlement_count_per_tribe",                //
      "settlement_count_per_tribe_stddev",         //
      "capital_settlement_count",                  //
      "capital_settlement_count_per_tribe",        //
      "capital_settlement_count_per_tribe_stddev", //
    };

    table o;
    o["__key_order"] = DATA_KEY_ORDER;
    o["savs"]        = maps_;
    o["tiles"]       = tiles_ / maps;

    o["settlement_count"] = settlement_count_ / maps;
    o["capital_settlement_count"] =
        capital_settlement_count_ / maps;

    for( e_tribe const tribe : enum_values<e_tribe> ) {
      o["settlement_count_per_tribe"][base::to_str( tribe )] =
          settlement_count_per_tribe_[tribe] / maps;
      o["settlement_count_per_tribe_stddev"]
       [base::to_str( tribe )] = stddev(
           settlement_count_per_tribe_[tribe],
           settlement_count_per_tribe_squared_[tribe], maps );
      o["capital_settlement_count_per_tribe"]
       [base::to_str( tribe )] =
           capital_settlement_count_per_tribe_[tribe] / maps;
      o["capital_settlement_count_per_tribe_stddev"]
       [base::to_str( tribe )] = stddev(
           capital_settlement_count_per_tribe_[tribe],
           capital_settlement_count_per_tribe_squared_[tribe],
           maps );
    }

    string const out_filename = generated_json_path( "data" );
    ofstream out( out_filename );
    CHECK( out.good(), "failed to generate file {}",
           out_filename );
    out << rcl::emit_json(
        o,
        rcl::JsonEmitOptions{ .key_order_tag = "__key_order" } );
  }

  void write() const override {
    emit_data_file();

    {
      GnuPlotSettings const settings{
        .title   = format( "Settlement Distribution by Column "
                           "(generated) ({}) [{}]",
                           stem_, maps_ ),
        .x_label = "X",
        .y_label = "Fraction per Column",
        .x_range = "1:56",
        .y_range = "0:.1",
      };
      CsvData csv_data{ .header = { "x", "total" }, .rows = {} };
      for( int x = 0; x < 56; ++x ) {
        vector<string> row{ /*x=*/to_string( x + 1 ) };
        {
          double const fraction =
              lookup( settlement_count_per_col_, x )
                  .value_or( 0 ) /
              double( settlement_count_ );
          row.push_back( to_string( fraction ) );
        }
        csv_data.rows.push_back( std::move( row ) );
      }
      generate_gnuplot(
          generated_dir(),
          format( "{}.settlement.distribution.all.cols.gnuplot",
                  stem_ ),
          settings, csv_data );
    }

    {
      GnuPlotSettings const settings{
        .title = format( "Settlement Distribution by Tribe and "
                         "Column (generated) ({}) [{}]",
                         stem_, maps_ ),
        .x_label = "X",
        .y_label = "Fraction per Column",
        .x_range = "1:56",
        .y_range = "0:.02",
      };
      CsvData csv_data{ .header = { "x" }, .rows = {} };
      for( e_tribe const tribe : enum_values<e_tribe> )
        csv_data.header.push_back( base::to_str( tribe ) );
      for( int x = 0; x < 56; ++x ) {
        vector<string> row{ /*x=*/to_string( x + 1 ) };
        for( e_tribe const tribe : enum_values<e_tribe> ) {
          double const fraction =
              lookup( settlement_count_per_col_per_tribe_[tribe],
                      x )
                  .value_or( 0 ) /
              double( settlement_count_ );
          row.push_back( to_string( fraction ) );
        }
        csv_data.rows.push_back( std::move( row ) );
      }
      generate_gnuplot(
          generated_dir(),
          format(
              "{}.settlement.distribution.tribes.cols.gnuplot",
              stem_ ),
          settings, csv_data );
    }

    {
      GnuPlotSettings const settings{
        .title   = format( "Capital Settlement Distribution by "
                           "Column (generated) ({}) [{}]",
                           stem_, maps_ ),
        .x_label = "X",
        .y_label = "Fraction per Column",
        .x_range = "1:56",
        .y_range = "0:.1",
      };
      CsvData csv_data{ .header = { "x", "total" }, .rows = {} };
      for( int x = 0; x < 56; ++x ) {
        vector<string> row{ /*x=*/to_string( x + 1 ) };
        {
          double const fraction =
              lookup( capital_settlement_count_per_col_, x )
                  .value_or( 0 ) /
              double( capital_settlement_count_ );
          row.push_back( to_string( fraction ) );
        }
        csv_data.rows.push_back( std::move( row ) );
      }
      generate_gnuplot(
          generated_dir(),
          format( "{}.capital.distribution.all.cols.gnuplot",
                  stem_ ),
          settings, csv_data );
    }

    {
      GnuPlotSettings const settings{
        .title =
            format( "Capital Settlement Distribution by Tribe "
                    "and Column (generated) ({}) [{}]",
                    stem_, maps_ ),
        .x_label = "X",
        .y_label = "Fraction per Column",
        .x_range = "1:56",
        .y_range = "0:.02",
      };
      CsvData csv_data{ .header = { "x" }, .rows = {} };
      for( e_tribe const tribe : enum_values<e_tribe> )
        csv_data.header.push_back( base::to_str( tribe ) );
      for( int x = 0; x < 56; ++x ) {
        vector<string> row{ /*x=*/to_string( x + 1 ) };
        for( e_tribe const tribe : enum_values<e_tribe> ) {
          double const fraction =
              lookup( capital_settlement_count_per_col_per_tribe_
                          [tribe],
                      x )
                  .value_or( 0 ) /
              double( capital_settlement_count_ );
          row.push_back( to_string( fraction ) );
        }
        csv_data.rows.push_back( std::move( row ) );
      }
      generate_gnuplot(
          generated_dir(),
          format( "{}.capital.distribution.tribes.cols.gnuplot",
                  stem_ ),
          settings, csv_data );
    }
  }

 private:
  string stem_;
  size map_sz_ = {};
  int maps_    = 0;
  int tiles_   = 0;

  int settlement_count_         = 0;
  int capital_settlement_count_ = 0;

  template<typename T>
  using TM = enum_map<e_tribe, T>;

  TM<int> __settlement_count_per_tribe_;
  TM<int> settlement_count_per_tribe_;
  TM<int> settlement_count_per_tribe_squared_;
  TM<int> __capital_settlement_count_per_tribe_;
  TM<int> capital_settlement_count_per_tribe_;
  TM<int> capital_settlement_count_per_tribe_squared_;

  map<int, int> settlement_count_per_col_;
  TM<map<int, int>> settlement_count_per_col_per_tribe_;
  map<int, int> capital_settlement_count_per_col_;
  TM<map<int, int>> capital_settlement_count_per_col_per_tribe_;
};

/****************************************************************
** LakeFrequencyStatsCollector
*****************************************************************/
struct LakeFrequencyStatsCollector : IMapStatsCollector {
  LakeFrequencyStatsCollector( string const& mode )
    : mode_( mode ) {
    CHECK( !mode_.empty() );
  }

  void collect( SSConst const& ss ) override {
    auto const& m = ss.terrain.map_matrix();
    CHECK( map_sz_ == size{} or map_sz_ == m.size() );
    map_sz_ = m.size();
    ++total_maps_;
    TerrainConnectivity const connectivity =
        compute_terrain_connectivity( m );
    on_all_tiles(
        m, [&]( point const tile, MapSquare const& center ) {
          // Skip arctic rows.
          if( tile.y == 0 || tile.y == map_sz_.h - 1 ) return;
          if( center.surface == e_surface::land ) {
            // Land.
            ++total_land_;
            bool has_adjacent_water = false;
            on_surrounding(
                m, tile,
                [&]( point const, MapSquare const& adjacent ) {
                  if( adjacent.surface == e_surface::water )
                    has_adjacent_water = true;
                } );
            if( has_adjacent_water )
              ++total_land_tiles_adjacent_to_water_;
          } else {
            // Water.
            ++total_water_;
            bool has_adjacent_land = false;
            on_surrounding(
                m, tile,
                [&]( point const, MapSquare const& adjacent ) {
                  if( adjacent.surface == e_surface::land )
                    has_adjacent_land = true;
                } );
            if( has_adjacent_land )
              ++total_water_tiles_adjacent_to_land_;
            bool const is_inland =
                is_inland_lake( connectivity, tile );
            if( is_inland ) ++total_inland_water_tiles_;
          }
        } );
  }

  void summarize() override {}

  void write() const override {
    double const metric = [&] {
      double const land_density =
          double( total_land_ ) / ( total_land_ + total_water_ );
      return pow( 1.0 / land_density, 1.5 ) *
             total_inland_water_tiles_ / total_land_;
    }();
    double const total_inland_water_tiles_per_map =
        double( total_inland_water_tiles_ ) / total_maps_;

    cdr::table o;
    o["total_maps"] = total_maps_;
    o["total_inland_water_tiles_per_map"] =
        total_inland_water_tiles_per_map;
    o["metric"] = metric;

    string const out_filename = format(
        "tools/auto-measure/sav-stats/lakes/generated/"
        "{}.lakes.json",
        mode_ );
    ofstream out( out_filename );
    CHECK( out.good(), "failed to open file {}", out_filename );
    out << rcl::emit_json( o );
  }

 private:
  string const mode_;
  size map_sz_                            = {};
  int total_maps_                         = 0;
  int total_land_                         = 0;
  int total_water_                        = 0;
  int total_inland_water_tiles_           = 0;
  int total_water_tiles_adjacent_to_land_ = 0;
  int total_land_tiles_adjacent_to_water_ = 0;
};

} // namespace

/****************************************************************
** Public API
*****************************************************************/
unique_ptr<IMapStatsCollector>
create_biome_density_stats_collector( std::string const& stem ) {
  return make_unique<BiomeDensityStatsCollector>( stem );
}

unique_ptr<IMapStatsCollector> create_river_stats_collector(
    string const& stem, double const tolerance ) {
  return make_unique<RiverStatsCollector>( stem, tolerance );
}

unique_ptr<IMapStatsCollector> create_formations_stats_collector(
    string const& mode ) {
  return make_unique<FormationsStatsCollector>( mode );
}

unique_ptr<IMapStatsCollector>
create_land_density_stats_collector( string const& stem ) {
  return make_unique<LandDensityStatsCollector>( stem );
}

unique_ptr<IMapStatsCollector>
create_lake_frequency_stats_collector( string const& mode ) {
  return make_unique<LakeFrequencyStatsCollector>( mode );
}

unique_ptr<IMapStatsCollector> create_native_stats_collector(
    string const& mode ) {
  return make_unique<NativeStatsCollector>( mode );
}

} // namespace rn
