-- This lambda will run on multiple OG savs and will gather some
-- statistics on the properties of the native (tribes, dwellings,
-- and units).
-----------------------------------------------------------------
-- Imports.
-----------------------------------------------------------------
local Q = require( 'lib.query' )
local json = require( 'moon.json' )
local plot = require( 'moon.plot' )

-----------------------------------------------------------------
-- Aliases.
-----------------------------------------------------------------
local format = assert( string.format )
local insert = assert( table.insert )

-----------------------------------------------------------------
-- Helpers.
-----------------------------------------------------------------
local function printfln( ... ) print( string.format( ... ) ) end

local PLOTS_DIR = 'natives/empirical'

local TRIBE_NAMES = assert( Q.TRIBE_NAMES )

-----------------------------------------------------------------
-- Data.
-----------------------------------------------------------------
-- The data here spans multiple savs.
local D = {
  savs=0,
  tiles=0,

  settlement_count=0,
  __settlement_count_per_tribe={},
  settlement_count_per_tribe={},
  settlement_count_per_tribe_squared={},
  settlement_count_per_col={},
  settlement_count_per_col_per_tribe={},

  capital_settlement_count=0,
  __capital_settlement_count_per_tribe={},
  capital_settlement_count_per_tribe={},
  capital_settlement_count_per_tribe_squared={},
  capital_settlement_count_per_col={},
  capital_settlement_count_per_col_per_tribe={},
}

-----------------------------------------------------------------
-- Lambda.
-----------------------------------------------------------------
local function terrain_at( J, tile )
  return Q.terrain_at( J, tile )
end

local function lambda( J )
  D.__settlement_count_per_tribe = {}
  D.__capital_settlement_count_per_tribe = {}

  D.savs = D.savs + 1

  for x = 1, 56 do
    D.settlement_count_per_col[x] =
        D.settlement_count_per_col[x] or 0
    D.capital_settlement_count_per_col[x] =
        D.capital_settlement_count_per_col[x] or 0
  end
  for _, tribe in ipairs( TRIBE_NAMES ) do
    D.settlement_count_per_col_per_tribe[tribe] =
        D.settlement_count_per_col_per_tribe[tribe] or {}
    D.capital_settlement_count_per_col_per_tribe[tribe] =
        D.capital_settlement_count_per_col_per_tribe[tribe] or {}
    for x = 1, 56 do
      D.settlement_count_per_col_per_tribe[tribe][x] =
          D.settlement_count_per_col_per_tribe[tribe][x] or 0
      D.capital_settlement_count_per_col_per_tribe[tribe][x] =
          D.capital_settlement_count_per_col_per_tribe[tribe][x] or
              0
    end
    D.__settlement_count_per_tribe[tribe] = 0
    D.settlement_count_per_tribe[tribe] =
        D.settlement_count_per_tribe[tribe] or 0
    D.settlement_count_per_tribe_squared[tribe] =
        D.settlement_count_per_tribe_squared[tribe] or 0
    D.__capital_settlement_count_per_tribe[tribe] = 0
    D.capital_settlement_count_per_tribe[tribe] =
        D.capital_settlement_count_per_tribe[tribe] or 0
    D.capital_settlement_count_per_tribe_squared[tribe] =
        D.capital_settlement_count_per_tribe_squared[tribe] or 0
  end

  for _, dwelling in ipairs( J.DWELLING ) do
    local xy = assert( dwelling['x, y'] )
    local x, _ = assert( tonumber( xy[1] ) ),
                 assert( tonumber( xy[2] ) )
    local nation_id = assert( dwelling.nation_id )
    local tribe = Q.tribe_name_for_nation_id( nation_id )

    D.settlement_count = D.settlement_count + 1
    D.settlement_count_per_col[x] =
        D.settlement_count_per_col[x] + 1
    D.settlement_count_per_col_per_tribe[tribe][x] =
        D.settlement_count_per_col_per_tribe[tribe][x] + 1
    D.__settlement_count_per_tribe[tribe] =
        D.__settlement_count_per_tribe[tribe] + 1
    D.settlement_count_per_tribe[tribe] =
        D.settlement_count_per_tribe[tribe] + 1

    if Q.is_dwelling_capital( dwelling ) then
      D.capital_settlement_count = D.capital_settlement_count + 1
      D.capital_settlement_count_per_col[x] =
          D.capital_settlement_count_per_col[x] + 1
      D.capital_settlement_count_per_col_per_tribe[tribe][x] =
          D.capital_settlement_count_per_col_per_tribe[tribe][x] +
              1
      D.__capital_settlement_count_per_tribe[tribe] =
          D.__capital_settlement_count_per_tribe[tribe] + 1
      D.capital_settlement_count_per_tribe[tribe] =
          D.capital_settlement_count_per_tribe[tribe] + 1
    end
  end

  for _, tribe in ipairs( TRIBE_NAMES ) do
    D.settlement_count_per_tribe_squared[tribe] =
        D.settlement_count_per_tribe_squared[tribe] +
            D.__settlement_count_per_tribe[tribe] ^ 2
    D.capital_settlement_count_per_tribe_squared[tribe] =
        D.capital_settlement_count_per_tribe_squared[tribe] +
            D.__capital_settlement_count_per_tribe[tribe] ^ 2
  end
end

local function compute_stddev( s1, s2, denominator )
  return (s2 / denominator - (s1 / denominator) ^ 2) ^ .5
end

local DATA_KEY_ORDER = {
  'savs', --
  'tiles', --
  'settlement_count', --
  'settlement_count_per_tribe', --
  'settlement_count_per_tribe_stddev', --
  'capital_settlement_count', --
  'capital_settlement_count_per_tribe', --
  'capital_settlement_count_per_tribe_stddev', --
}

local function finished( mode )
  local o = { __key_order=DATA_KEY_ORDER }

  o.savs = D.savs
  o.tiles = D.tiles / D.savs

  o.settlement_count = D.settlement_count / D.savs
  o.capital_settlement_count = D.capital_settlement_count /
                                   D.savs

  o.settlement_count_per_tribe = {}
  for _, tribe in ipairs( TRIBE_NAMES ) do
    o.settlement_count_per_tribe[tribe] =
        D.settlement_count_per_tribe[tribe] / D.savs
  end

  o.capital_settlement_count_per_tribe = {}
  for _, tribe in ipairs( TRIBE_NAMES ) do
    o.capital_settlement_count_per_tribe[tribe] =
        D.capital_settlement_count_per_tribe[tribe] / D.savs
  end

  o.settlement_count_per_tribe_stddev = {}
  for _, tribe in ipairs( TRIBE_NAMES ) do
    o.settlement_count_per_tribe_stddev[tribe] =
        compute_stddev( D.settlement_count_per_tribe[tribe],
                        D.settlement_count_per_tribe_squared[tribe],
                        D.savs )
  end

  o.capital_settlement_count_per_tribe_stddev = {}
  for _, tribe in ipairs( TRIBE_NAMES ) do
    o.capital_settlement_count_per_tribe_stddev[tribe] =
        compute_stddev(
            D.capital_settlement_count_per_tribe[tribe],
            D.capital_settlement_count_per_tribe_squared[tribe],
            D.savs )
  end

  do
    local file = format( '%s/%s.data.json', PLOTS_DIR, mode )
    printfln( 'writing file %s...', file )
    local f<close> = assert( io.open( file, 'w' ) )
    local emit = function( bit ) f:write( bit ) end
    json.write( o, 2, emit )
  end

  do
    local opts = {
      title=format(
          'Settlement Distribution by Column (empirical) (%s) [%d]',
          mode, D.savs ),
      x_label='X', --
      y_label='Fraction per Column', --
      x_range='1:56', --
      y_range='0:.1', --
    }
    local csv_data = { header={ 'x', 'total' }, rows={} }
    for x = 1, 56 do
      local row = { x }
      do
        local val = D.settlement_count_per_col[x] /
                        D.settlement_count
        insert( row, val )
      end
      insert( csv_data.rows, row )
    end
    local path = format(
                     '%s/%s.settlement.distribution.all.cols.gnuplot',
                     PLOTS_DIR, mode )
    plot.line_graph_to_file( path, csv_data, opts )
  end

  do
    local opts = {
      title=format(
          'Settlement Distribution by Tribe and Column (empirical) (%s) [%d]',
          mode, D.savs ),
      x_label='X', --
      y_label='Fraction per Column', --
      x_range='1:56', --
      y_range='0:.02', --
    }
    local csv_data = { header={ 'x' }, rows={} }
    for _, tribe in ipairs( TRIBE_NAMES ) do
      insert( csv_data.header, tribe )
    end
    for x = 1, 56 do
      local row = { x }
      for _, tribe in ipairs( TRIBE_NAMES ) do
        local val =
            D.settlement_count_per_col_per_tribe[tribe][x] /
                D.settlement_count
        insert( row, val )
      end
      insert( csv_data.rows, row )
    end
    local path = format(
                     '%s/%s.settlement.distribution.tribes.cols.gnuplot',
                     PLOTS_DIR, mode )
    plot.line_graph_to_file( path, csv_data, opts )
  end

  do
    local opts = {
      title=format(
          'Capital Settlement Distribution by Column (empirical) (%s) [%d]',
          mode, D.savs ),
      x_label='X', --
      y_label='Fraction per Column', --
      x_range='1:56', --
      y_range='0:.1', --
    }
    local csv_data = { header={ 'x', 'total' }, rows={} }
    for x = 1, 56 do
      local row = { x }
      do
        local val = D.capital_settlement_count_per_col[x] /
                        D.capital_settlement_count
        insert( row, val )
      end
      insert( csv_data.rows, row )
    end
    local path = format(
                     '%s/%s.capital.distribution.all.cols.gnuplot',
                     PLOTS_DIR, mode )
    plot.line_graph_to_file( path, csv_data, opts )
  end

  do
    local opts = {
      title=format(
          'Capital Settlement Distribution by Tribe and Column (empirical) (%s) [%d]',
          mode, D.savs ),
      x_label='X', --
      y_label='Fraction per Column', --
      x_range='1:56', --
      y_range='0:.02', --
    }
    local csv_data = { header={ 'x' }, rows={} }
    for _, tribe in ipairs( TRIBE_NAMES ) do
      insert( csv_data.header, tribe )
    end
    for x = 1, 56 do
      local row = { x }
      for _, tribe in ipairs( TRIBE_NAMES ) do
        local val =
            D.capital_settlement_count_per_col_per_tribe[tribe][x] /
                D.capital_settlement_count
        insert( row, val )
      end
      insert( csv_data.rows, row )
    end
    local path = format(
                     '%s/%s.capital.distribution.tribes.cols.gnuplot',
                     PLOTS_DIR, mode )
    plot.line_graph_to_file( path, csv_data, opts )
  end
end

-----------------------------------------------------------------
-- Collection stage.
-----------------------------------------------------------------
-- This gets run once after all modes are run (which happen in
-- separate processes) to collect all of their results.
local function collect() print( 'collecting...' ) end

-----------------------------------------------------------------
-- Lambda.
-----------------------------------------------------------------
return { lambda=lambda, finished=finished, collect=collect }