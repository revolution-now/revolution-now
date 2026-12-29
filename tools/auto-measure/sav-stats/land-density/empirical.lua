-- This lambda will run on multiple savs and will gather some
-- statistics on the density of land as a function of x/y.
-----------------------------------------------------------------
-- Imports.
-----------------------------------------------------------------
local Q = require( 'lib.query' )

local plot = require( 'moon.plot' )

-----------------------------------------------------------------
-- Aliases.
-----------------------------------------------------------------
local insert = table.insert
local floor = math.floor
local sort = table.sort
local format = string.format

-----------------------------------------------------------------
-- Helpers.
-----------------------------------------------------------------
local PLOTS_DIR = 'land-density/empirical'

-----------------------------------------------------------------
-- Data.
-----------------------------------------------------------------
-- The data here spans multiple savs.
local D = {
  total_savs=0,
  land_no_arctic=0,
  land_by_col={},
  land_by_row={},
  arctic_by_row={},
  overall_density={},
}

-----------------------------------------------------------------
-- Lambda.
-----------------------------------------------------------------
-- Run once per sav.
local function lambda( json )
  D.total_savs = D.total_savs + 1
  local total_land_no_arctic = 0
  Q.on_all_tiles( function( tile )
    D.land_by_col[tile.x] = D.land_by_col[tile.x] or 0
    D.land_by_row[tile.y] = D.land_by_row[tile.y] or 0
    D.arctic_by_row[tile.y] = D.arctic_by_row[tile.y] or 0
    local terrain = Q.terrain_at( json, tile )
    if terrain.surface ~= 'land' then goto continue end
    -- Exclude arctic from density stats.
    if tile.y == 1 or tile.y == 70 then
      D.arctic_by_row[tile.y] = D.arctic_by_row[tile.y] + 1
      assert( terrain.ground == 'arctic' )
    else
      total_land_no_arctic = total_land_no_arctic + 1
      D.land_no_arctic = D.land_no_arctic + 1
      D.land_by_col[tile.x] = D.land_by_col[tile.x] + 1
      D.land_by_row[tile.y] = D.land_by_row[tile.y] + 1
    end
    ::continue::
  end )
  local overall_density = total_land_no_arctic / (56 * (70 - 2))
  local overall_density_bucket =
      floor( overall_density * 100 ) / 100
  D.overall_density[overall_density_bucket] =
      D.overall_density[overall_density_bucket] or 0
  D.overall_density[overall_density_bucket] =
      D.overall_density[overall_density_bucket] + 1
end

-----------------------------------------------------------------
-- Final.
-----------------------------------------------------------------
local function write_spatial_density( mode )
  local opts = {
    title=format( 'Spatial Land Density (empirical) (%s) [%d]',
                  mode, D.total_savs ),
    x_label='spatial coordinate',
    y_label='density',
    y_range='0:1.0',
    x_range='0:1.0',
  }
  local csv_data = {
    header={ 'coordinate', 'x', 'y', 'overall', 'arctic' },
    rows={},
  }
  local density = D.land_no_arctic /
                      (56 * (70 - 2) * D.total_savs)
  for p = 0, 1, .001 do
    local row = { tostring( p ) }
    local x = floor( p * 56 + 1 )
    local y = floor( p * 70 + 1 )
    assert( x >= 1 )
    assert( y >= 1 )
    assert( x <= 56 )
    assert( y <= 70 )
    local count_x = assert( D.land_by_col[x] )
    local count_y = assert( D.land_by_row[y] )
    -- x means "by column", and there are 70 tiles in a column.
    -- y means "by row", and there are 56 tiles in a row.
    local density_x = count_x / ((70 - 2) * D.total_savs)
    local density_y = count_y / (56 * D.total_savs)
    local arctic_density = assert( D.arctic_by_row[y] ) /
                               (56 * D.total_savs)
    insert( row, density_x )
    insert( row, density_y )
    insert( row, density )
    insert( row, arctic_density )
    insert( csv_data.rows, row )
  end
  local path = format( '%s/%s.spatial.gnuplot', PLOTS_DIR, mode )
  plot.line_graph_to_file( path, csv_data, opts )
end

local function write_overall_density( mode )

  local opts = {
    title=format( 'Overall Land Density (empirical) (%s) [%d]',
                  mode, D.total_savs ),
    x_label='density',
    y_label='frequency',
    y_range='0:*',
    x_range='0:0.5',
  }
  local csv_data = { header={ 'density', 'frequency' }, rows={} }
  local sorted = {}
  for k, v in pairs( D.overall_density ) do
    -- 100 because our bucket size is .01
    insert( sorted,
            { bucket=k, frequency=100 * v / D.total_savs } )
  end
  sort( sorted, function( l, r )
    return assert( l.bucket ) < assert( r.bucket )
  end )
  for _, pair in ipairs( sorted ) do
    local row = {}
    insert( row, assert( pair.bucket ) )
    insert( row, assert( pair.frequency ) )
    insert( csv_data.rows, row )
  end
  local path = format( '%s/%s.overall.gnuplot', PLOTS_DIR, mode )
  plot.line_graph_to_file( path, csv_data, opts )
end

-- Run once when finished alls avs.
local function finished( mode )
  write_spatial_density( mode )
  write_overall_density( mode )
end

-----------------------------------------------------------------
-- Collection stage.
-----------------------------------------------------------------
-- This gets run once after all modes are run (which happen in
-- separate processes) to collect all of their results.
local function collect() end

-----------------------------------------------------------------
-- Lambda.
-----------------------------------------------------------------
return { lambda=lambda, finished=finished, collect=collect }