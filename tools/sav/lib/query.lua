local M = {}

-- FIXME: get rid of the hard-coded map sizes. This probably will
-- require putting the methods into an object that holds the json
-- value, which is probably good to do anyway.

-----------------------------------------------------------------
-- Imports.
-----------------------------------------------------------------
local freeze = require( 'moon.freeze' )

-----------------------------------------------------------------
-- Aliases.
-----------------------------------------------------------------
local insert = table.insert
local format = string.format
local abs = math.abs
local harden = assert( freeze.harden )

-----------------------------------------------------------------
-- Metadata.
-----------------------------------------------------------------
local OG_HILLS_RIVER = {
  ['    ']={},
  ['^   ']={ HILLS=true },
  ['~   ']={ MINOR_RIVER=true },
  ['~^  ']={ HILLS=true, MINOR_RIVER=true },
  ['^^  ']={ MOUNTAINS=true },
  ['~~  ']={ MAJOR_RIVER=true },
  ['~~^^']={ MOUNTANIS=true, MAJOR_RIVER=true },
}

local NATION_NAMES = {
  'english', --
  'french', --
  'spanish', --
  'dutch', --
}

local NATION_TO_JSON = {
  english='England',
  french='France',
  spanish='Spain',
  dutch='Netherlands',
}

-- FIXME: import this from smcol_sav_struct.json
local NATION_4BIT_SHORT = {
  'EN', --
  'FR', --
  'SP', --
  'NL', --
  'in', --
  'az', --
  'aw', --
  'ir', --
  'ch', --
  'ap', --
  'si', --
  'tu', --
  '  ', --
}

-- FIXME: import this from smcol_sav_struct.json
local JSON_PROFESSION_TO_VALUE = {
  ['Expert farmer']='00',
  ['Master sugar planter']='01',
  ['Master tobacco planter']='02',
  ['Master cotton planter']='03',
  ['Expert fur trapper']='04',
  ['Expert lumberjack']='05',
  ['Expert ore miner']='06',
  ['Expert silver miner']='07',
  ['Expert fisherman']='08',
  ['Master distiller']='09',
  ['Master tobacconist']='0A',
  ['Master weaver']='0B',
  ['Master fur trader']='0C',
  ['Master carpenter']='0D',
  ['Master blacksmith']='0E',
  ['Master gunsmith']='0F',
  ['Firebrand preacher']='10',
  ['Elder statesman']='11',
  ['Expert teacher']='12',
  ['*(Free colonist)']='13',
  ['Hardy pioneer']='14',
  ['Veteran soldier']='15',
  ['Seasoned scout']='16',
  ['Veteran dragoon']='17',
  ['Jesuit missionary']='18',
  ['Indentured servant']='19',
  ['Petty criminal']='1A',
  ['Indian convert']='1B',
  ['Free colonist']='1C',
}

local UNIT_TO_JSON_PROFESSION = {
  expert_farmer='Expert farmer',
  master_sugar_planter='Master sugar planter',
  master_tobacco_planter='Master tobacco planter',
  master_cotton_planter='Master cotton planter',
  expert_fur_trapper='Expert fur trapper',
  expert_lumberjack='Expert lumberjack',
  expert_ore_miner='Expert ore miner',
  expert_silver_miner='Expert silver miner',
  expert_fisherman='Expert fisherman',
  master_distiller='Master distiller',
  master_tobacconist='Master tobacconist',
  master_weaver='Master weaver',
  master_fur_trader='Master fur trader',
  master_carpenter='Master carpenter',
  master_blacksmith='Master blacksmith',
  master_gunsmith='Master gunsmith',
  firebranch_preacher='Firebrand preacher',
  elder_statesman='Elder statesman',
  expert_teacher='Expert teacher',
  unused_free_colonist='*(Free colonist)',
  hardy_pioneer='Hardy pioneer',
  veteran_soldier='Veteran soldier',
  seasoned_scout='Seasoned scout',
  veteran_dragoon='Veteran dragoon',
  jesuit_missionary='Jesuit missionary',
  indentured_servant='Indentured servant',
  petty_criminal='Petty criminal',
  native_convert='Indian convert',
  free_colonist='Free colonist',
}

local UNIT_TO_JSON_UNIT_TYPE = {
  colonist='Colonist',
  soldier='Soldier',
  pioneer='Pioneer',
  missionary='Missionary',
  dragoon='Dragoon',
  scout='Scout',
  regular='Tory regular',
  continental_cavalry='Continental cavalry',
  cavalry='Tory cavalry',
  continental_army='Continental army',
  treasure='Treasure',
  artillery='Artillery',
  wagon_train='Wagon train',
  caravel='Caravel',
  merchantman='Merchantman',
  galleon='Galleon',
  privateer='Privateer',
  frigate='Frigate',
  man_o_war='Man-O-War',
  brave='Brave',
  armed_brave='Armed brave',
  mounted_brave='Mounted brave',
  mounted_warrior='Mounted warrior',
}

-- 1-based.
function M.name_for_nation_idx( idx )
  return assert( NATION_NAMES[idx] )
end

function M.nation_to_idx( nation )
  if type( nation ) == 'number' then
    assert( nation >= 1 )
    assert( nation <= 4 )
    return nation
  end
  for idx, name in ipairs( NATION_NAMES ) do
    if name == nation then return idx end
  end
  error( 'failed to find nation named ' .. tostring( nation ) )
end

function M.nation_name( nation )
  return M.name_for_nation_idx( M.nation_to_idx( nation ) )
end

local OG_REGION_ID_TO_INT = {
  [' 0']=0, --
  [' 1']=1, --
  [' 2']=2, --
  [' 3']=3, --
  [' 4']=4, --
  [' 5']=5, --
  [' 6']=6, --
  [' 7']=7, --
  [' 8']=8, --
  [' 9']=9, --
  ['10']=10, --
  ['11']=11, --
  ['12']=12, --
  ['13']=13, --
  ['14']=14, --
  ['15']=15, --
}

local OG_TERRAIN_TYPES = {
  -- LuaFormatter off
  -- Bare (no forest).
  ['tu ']={ surface='land',  ground='tundra',    forest=false },
  ['de ']={ surface='land',  ground='desert',    forest=false },
  ['pl ']={ surface='land',  ground='plains',    forest=false },
  ['pr ']={ surface='land',  ground='prairie',   forest=false },
  ['gr ']={ surface='land',  ground='grassland', forest=false },
  ['sa ']={ surface='land',  ground='savannah',  forest=false },
  ['mr ']={ surface='land',  ground='marsh',     forest=false },
  ['sw ']={ surface='land',  ground='swamp',     forest=false },
  ['arc']={ surface='land',  ground='arctic',    forest=false },
  -- Forest.
  ['tuF']={ surface='land',  ground='tundra',    forest=true, forest_name='boreal'    },
  ['deF']={ surface='land',  ground='desert',    forest=true, forest_name='scrub'     },
  ['plF']={ surface='land',  ground='plains',    forest=true, forest_name='mixed'     },
  ['prF']={ surface='land',  ground='prairie',   forest=true, forest_name='broadleaf' },
  ['grF']={ surface='land',  ground='grassland', forest=true, forest_name='conifer'   },
  ['saF']={ surface='land',  ground='savannah',  forest=true, forest_name='tropical'  },
  ['mrF']={ surface='land',  ground='marsh',     forest=true, forest_name='wetland'   },
  ['swF']={ surface='land',  ground='swamp',     forest=true, forest_name='rain'      },
  -- Water.
  ['~~~']={ surface='water', sea_lane=false },
  ['~:~']={ surface='water', sea_lane=true  },
  -- LuaFormatter on
}

-- These are alternate ones found in some old saves.
OG_TERRAIN_TYPES['tuW'] = assert( OG_TERRAIN_TYPES['tuF'] )
OG_TERRAIN_TYPES['deW'] = assert( OG_TERRAIN_TYPES['deF'] )
OG_TERRAIN_TYPES['plW'] = assert( OG_TERRAIN_TYPES['plF'] )
OG_TERRAIN_TYPES['prW'] = assert( OG_TERRAIN_TYPES['prF'] )
OG_TERRAIN_TYPES['grW'] = assert( OG_TERRAIN_TYPES['grF'] )
OG_TERRAIN_TYPES['saW'] = assert( OG_TERRAIN_TYPES['saF'] )
OG_TERRAIN_TYPES['mrW'] = assert( OG_TERRAIN_TYPES['mrF'] )
OG_TERRAIN_TYPES['swW'] = assert( OG_TERRAIN_TYPES['swF'] )

OG_TERRAIN_TYPES = harden( OG_TERRAIN_TYPES )

-- Ordering matters here.
M.TRIBE_NAMES = {
  'inca', --
  'aztec', --
  'arawak', --
  'iroquois', --
  'cherokee', --
  'apache', --
  'sioux', --
  'tupi', --
}

local NATION_ID_TO_TRIBE = {
  ['Inca']='inca',
  ['Aztec']='aztec',
  ['Arawak']='arawak',
  ['Iroquois']='iroquois',
  ['Cherokee']='cherokee',
  ['Apache']='apache',
  ['Sioux']='sioux',
  ['Tupi']='tupi',
}

-----------------------------------------------------------------
-- Utilities.
-----------------------------------------------------------------
local function bool( o ) return not not o end

-- Creates a fancy coord object. Should always use this to create
-- a coord.
local function coord_for( x, y )
  -- The __coord can be used to identify a coord as an object.
  return setmetatable( { x=x, y=y }, {
    __eq=function( l, r ) return l.x == r.x and l.y == r.y; end,
    __index=function( tbl, k )
      if k == '__coord' then return true end
      local res = rawget( tbl, k )
      assert( res, 'attempt to read non-existent key from coord.' )
      return res
    end,
    __newindex=function()
      error( 'cannot add new fields to a coord object.' )
    end,
    __tostring=function( tbl )
      return format( '{x=%d,y=%d}', tbl.x, tbl.y )
    end,
    __metatable=false,
  } )
end
M.coord_for = coord_for

local function filter_tiles_exist( tiles )
  local coords_exist = {}
  for _, coord in ipairs( tiles ) do
    if M.square_exists( coord ) then
      insert( coords_exist, coord )
    end
  end
  return coords_exist
end

-- Will return ONLY tiles that exist. Will NOT include input tile.
function M.surrounding_coords( cc )
  local coords_all = {
    coord_for( cc.x - 1, cc.y - 1 ),
    coord_for( cc.x + 0, cc.y - 1 ),
    coord_for( cc.x + 1, cc.y - 1 ),
    coord_for( cc.x - 1, cc.y + 0 ),
    coord_for( cc.x + 1, cc.y + 0 ),
    coord_for( cc.x - 1, cc.y + 1 ),
    coord_for( cc.x + 0, cc.y + 1 ),
    coord_for( cc.x + 1, cc.y + 1 ),
  }
  return filter_tiles_exist( coords_all )
end

-- Will return ONLY tiles that exist. Will NOT include input tile.
function M.surrounding_coords_cardinal( cc )
  local coords_all = {
    coord_for( cc.x + 0, cc.y - 1 ),
    coord_for( cc.x - 1, cc.y + 0 ),
    coord_for( cc.x + 1, cc.y + 0 ),
    coord_for( cc.x + 0, cc.y + 1 ),
  }
  return filter_tiles_exist( coords_all )
end

-- Will return ONLY tiles that exist. Will NOT include input tile.
function M.surrounding_coords_sides( cc )
  local coords_all = {
    coord_for( cc.x - 1, cc.y + 0 ),
    coord_for( cc.x + 1, cc.y + 0 ),
  }
  return filter_tiles_exist( coords_all )
end

-- This will return true if the tiles are adjacent but NOT the
-- same.
function M.coords_are_adjacent( c1, c2 )
  assert( c1.__coord )
  assert( c2.__coord )
  if c1 == c2 then return false end
  local ok = { [0]=true, [1]=true }
  return ok[abs( c1.x - c2.x )] and ok[abs( c1.y - c2.y )]
end

-----------------------------------------------------------------
-- HEADER
-----------------------------------------------------------------
function M.set_difficulty( json, difficulty )
  assert( json.HEADER )
  local jvalues = {
    discoverer='Discoverer', --
    explorer='Explorer', --
    conquistador='Conquistador', --
    governor='Governor', --
    viceroy='Viceroy', --
  }
  local jvalue = assert( jvalues[difficulty] )
  json.HEADER.difficulty = jvalue
end

-----------------------------------------------------------------
-- Land View
-----------------------------------------------------------------
function M.set_white_box( json, coord )
  assert( json.STUFF.white_box_x )
  assert( json.STUFF.white_box_y )
  json.STUFF.white_box_x = assert( coord.x )
  json.STUFF.white_box_y = assert( coord.y )
end

function M.on_surrounding_tiles( coord, fn )
  local tiles = M.surrounding_coords( coord )
  for _, tile in ipairs( tiles ) do fn( tile ) end
end

function M.on_surrounding_tiles_cardinal( coord, fn )
  local tiles = M.surrounding_coords_cardinal( coord )
  for _, tile in ipairs( tiles ) do fn( tile ) end
end

function M.on_surrounding_tiles_sides( coord, fn )
  local tiles = M.surrounding_coords_sides( coord )
  for _, tile in ipairs( tiles ) do fn( tile ) end
end

function M.on_non_arctic_surrounding_tiles( coord, fn )
  local tiles = M.surrounding_coords( coord )
  for _, tile in ipairs( tiles ) do
    if tile.y == 1 or tile.y == 70 then goto continue end
    fn( tile )
    ::continue::
  end
end

function M.on_non_arctic_surrounding_tiles_cardinal( coord, fn )
  local tiles = M.surrounding_coords_cardinal( coord )
  for _, tile in ipairs( tiles ) do
    if tile.y == 1 or tile.y == 70 then goto continue end
    fn( tile )
    ::continue::
  end
end

-----------------------------------------------------------------
-- COLONY
-----------------------------------------------------------------
local function unpack_xy( o )
  local x = assert( o['x, y'][1] )
  local y = assert( o['x, y'][2] )
  assert( type( x ) == 'number' )
  assert( type( y ) == 'number' )
  assert( x >= 1 )
  assert( y >= 1 )
  assert( x <= 56 )
  assert( y <= 70 )
  return coord_for( x, y )
end

function M.coord_for_colony( colony ) return unpack_xy( colony ) end

function M.set_colony_fortification( colony, fortification )
  local jvalues = {
    none='0', --
    stockade='1', --
    fort='2', --
    fortress='3', --
  }
  local jvalue = assert( jvalues[fortification] )
  colony.buildings.fortification = jvalue
end

function M.set_colony_stock( colony, commodity, quantity )
  assert( type( quantity ) == 'number' )
  assert( quantity >= 0 )
  assert( colony.stock[commodity] )
  colony.stock[commodity] = assert( quantity )
end

-- Will return ONLY tiles that exist. Will NOT include colony tile.
function M.tiles_around_colony( colony )
  return M.surrounding_coords( M.coord_for_colony( colony ) )
end

-- Will do ONLY tiles that exist. Will NOT include colony tile.
function M.on_tiles_around_colony( colony, fn )
  local tiles = M.tiles_around_colony( colony )
  for _, tile in ipairs( tiles ) do fn( tile ) end
end

-----------------------------------------------------------------
-- DWELLING
-----------------------------------------------------------------
function M.coord_for_dwelling( dwelling )
  return unpack_xy( dwelling )
end

function M.is_dwelling_capital( dwelling )
  local capital = dwelling.BLCS.capital
  assert( type( capital ) == 'boolean' )
  return capital
end

-----------------------------------------------------------------
-- TRIBE
-----------------------------------------------------------------
function M.tribe_name_for_nation_id( nation_id )
  assert( nation_id )
  return assert( NATION_ID_TO_TRIBE[nation_id],
                 'no tribe for nation id ' .. nation_id )
end

-----------------------------------------------------------------
-- PLAYER
-----------------------------------------------------------------
function M.find_unique_human( json )
  local found = nil
  for i, player in ipairs( json.PLAYER ) do
    assert( player.control )
    if player.control == 'PLAYER' then
      assert( not found,
              'multiple HUMAN players found when one single one expected.' )
      found = i
    end
  end
  return found
end

function M.find_REF( json )
  assert( json.HEADER.game_flags_1.independence_declared,
          'REF will not exist before independence is declared.' )
  local found = nil
  for i, player in ipairs( json.PLAYER ) do
    assert( player.control )
    if player.control == 'AI' then
      assert( not found,
              'multiple AI players found when one single REF expected.' )
      found = i
    end
  end
  return found
end

-----------------------------------------------------------------
-- UNIT
-----------------------------------------------------------------
local function set_unit_type( o, unit )
  local type = UNIT_TO_JSON_UNIT_TYPE[unit]
  local profession = UNIT_TO_JSON_PROFESSION[unit]
  if type and profession then
    o.type = type
    o.profession_or_treasure_amount = profession
    return
  end

  local function lookup_type( ng_name )
    o.type = assert( UNIT_TO_JSON_UNIT_TYPE[ng_name],
                     'failed to look up ' .. tostring( ng_name ) ..
                         ' in json unit type table.' )
  end

  local function lookup_profession( ng_name )
    local val = assert( JSON_PROFESSION_TO_VALUE[assert(
                            UNIT_TO_JSON_PROFESSION[ng_name] )] )
    o.profession_or_treasure_amount = val
  end

  if unit:match( '^expert_' ) then
    lookup_type( 'colonist' )
    lookup_profession( unit )
    return
  end

  local map = {
    soldier={ type_key='soldier', profession_key='free_colonist' },
    dragoon={ type_key='dragoon', profession_key='free_colonist' },
    veteran_soldier={
      type_key='soldier',
      profession_key='veteran_soldier',
    },
    veteran_dragoon={
      type_key='dragoon',
      profession_key='veteran_dragoon',
    },
    artillery={
      type_key='artillery',
      profession_key='free_colonist',
    },
    damaged_artillery={
      type_key='artillery',
      profession_key='free_colonist',
      damaged=true,
    },
    continental_army={
      type_key='continental_army',
      profession_key='veteran_soldier',
    },
    continental_cavalry={
      type_key='continental_cavalry',
      -- NOTE: OG does veteran_soldier here, not veteran_dragoon.
      profession_key='veteran_soldier',
    },
    wagon_train={
      type_key='wagon_train',
      profession_key='expert_farmer',
    },
    petty_criminal={
      type_key='colonist',
      profession_key='petty_criminal',
    },
    indentured_servant={
      type_key='colonist',
      profession_key='indentured_servant',
    },
    -- TODO: add more here.
  }

  if map[unit] then
    lookup_type( map[unit].type_key )
    lookup_profession( map[unit].profession_key )
    if map[unit].damaged then o.unknown15.damaged = true end
    return
  end

  error( 'setting unit type ' .. unit .. ' not supported.' )
end

local function new_unit()
  local unit = {
    ['x, y']={ 0, 0 },
    type='Colonist',
    nation_info={
      nation_id='England',
      vis_to_english=false,
      vis_to_french=false,
      vis_to_spanish=false,
      vis_to_dutch=false,
    },
    unknown15={
      unknown15a='0000000', --
      damaged=false, --
    },
    moves=0,
    origin_settlement=255,
    ai_plan_mode='X',
    orders='none',
    goto_x=1,
    goto_y=1,
    unknown18='00',
    holds_occupied=0,
    cargo_items={
      { cargo_1='food', cargo_2='food' },
      { cargo_1='food', cargo_2='food' },
      { cargo_1='food', cargo_2='food' },
    },
    cargo_hold={ 0, 0, 0, 0, 0, 0 },
    turns_worked=0,
    profession_or_treasure_amount=assert(
        JSON_PROFESSION_TO_VALUE['Free colonist'] ),
    transport_chain={
      next_unit_idx=-1, --
      prev_unit_idx=-1, --
    },
  }
  return unit
end

local function recalc_unit_chain( json, coord )
  local prev_idx = -1
  for idx, unit in ipairs( json.UNIT ) do
    local json_idx = idx - 1
    local unit_x = assert( unit['x, y'][1] )
    local unit_y = assert( unit['x, y'][2] )
    assert( type( unit_x ) == 'number' )
    assert( type( unit_y ) == 'number' )
    if unit_x == coord.x and unit_y == coord.y then
      local chain = assert( unit.transport_chain )
      chain.prev_unit_idx = prev_idx
      chain.next_unit_idx = -1
      if prev_idx ~= -1 then
        json.UNIT[prev_idx + 1].transport_chain.next_unit_idx =
            json_idx
      end
      prev_idx = json_idx
    end
  end
end

function M.add_unit_to_map( json, unit, nation, coord, options )
  options = options or {}
  options.orders = options.orders or 'none'
  options.finished_turn = options.finished_turn or false

  nation = M.nation_name( nation )
  assert( M.square_exists( coord ) )

  -- Create empty unit object.
  local o = new_unit()

  -- Set fields.
  o['x, y'] = { coord.x, coord.y }
  -- This handles:
  --   o.type
  --   o.profession_or_treasure_amount
  --   o.unknown15.damaged.
  set_unit_type( o, unit )
  o.nation_info.nation_id = NATION_TO_JSON[nation]
  assert( o.nation_info.nation_id, format(
              'nation %s does not exist.', tostring( nation ) ) )
  o.orders = options.orders
  o.moves = options.finished_turn and 255 or 0

  -- Increment HEADER.unit_count.
  json.HEADER.unit_count = json.HEADER.unit_count + 1

  -- Insert unit object.
  insert( json.UNIT, o )

  -- Redo next/prev unit idx.
  recalc_unit_chain( json, coord )

  -- Set has_unit = 'U'.
  local mask = M.lookup_grid( json.MASK, coord )
  mask.has_unit = 'U'

  -- Set visitor_nation on tile.
  M.set_visitor_nation( json, coord, nation )

  -- Set visitor nation on surroundings if desired.
  local surrounding = M.surrounding_coords( coord )
  for _, tile in ipairs( surrounding ) do
    M.set_visitor_nation_if_empty( json, tile, nation )
  end
end

-----------------------------------------------------------------
-- Map general.
-----------------------------------------------------------------
function M.square_exists( coord )
  local x = assert( coord.x )
  local y = assert( coord.y )
  return x >= 1 and x <= 56 and y >= 1 and y <= 70
end

function M.rastorize( coord ) return coord.y * 58 + coord.x end

function M.unrastorize( n )
  local y = n // 58
  local x = n % 58
  return coord_for( x, y )
end

function M.lookup_grid( grid, coord )
  assert( M.square_exists( coord ) )
  -- +1 for lua 1-based lists.
  return assert( grid[M.rastorize( coord ) + 1] )
end

function M.on_all_tiles( fn )
  -- NOTE: the 1 starting values here are NOT because of lua,
  -- they are because the OG has a border of tiles around the
  -- visible map, so e.g. (0,0) exists but is not visible. The
  -- visible part of the map is 56x70. In otherwords, the below
  -- coordinates are actually zero-based. The lookup function
  -- will adjust for Lua.
  for y = 1, 70 do
    for x = 1, 56 do
      fn( coord_for( x, y ) ) --
    end
  end
end

-- Same as above but excludes arctic rows.
function M.on_all_non_arctic_tiles( fn )
  for y = 2, 70 - 1 do
    for x = 1, 56 do
      fn( coord_for( x, y ) ) --
    end
  end
end

-----------------------------------------------------------------
-- TILE
-----------------------------------------------------------------
function M.is_arctic( json, coord )
  local square = M.lookup_grid( json.TILE, coord )
  local tile = assert( square.tile )
  return tile == 'arc'
end

function M.is_water( json, coord )
  local square = M.lookup_grid( json.TILE, coord )
  local tile = assert( square.tile )
  return tile == '~~~' or tile == '~:~'
end

function M.is_land( json, coord )
  return not M.is_water( json, coord )
end

function M.terrain_at( json, coord )
  local square = M.lookup_grid( json.TILE, coord )
  local tile = assert( square.tile )
  return assert( OG_TERRAIN_TYPES[tile] )
end

function M.has_forest( json, coord )
  local square = M.terrain_at( json, coord )
  if assert( square.surface ) == 'water' then return false end
  return square.forest
end

function M.hill_river( json, coord )
  local square = M.lookup_grid( json.TILE, coord )
  local hill_river = assert( square.hill_river )
  return hill_river
end

function M.has_river( json, coord )
  local hill_river = assert( M.hill_river( json, coord ) )
  local contents = assert( OG_HILLS_RIVER[hill_river] )
  return bool( contents.MINOR_RIVER or contents.MAJOR_RIVER )
end

function M.has_minor_river( json, coord )
  local hill_river = assert( M.hill_river( json, coord ) )
  local contents = assert( OG_HILLS_RIVER[hill_river] )
  return bool( contents.MINOR_RIVER )
end

function M.has_major_river( json, coord )
  local hill_river = assert( M.hill_river( json, coord ) )
  local contents = assert( OG_HILLS_RIVER[hill_river] )
  return bool( contents.MAJOR_RIVER )
end

function M.has_hills( json, coord )
  local hill_river = assert( M.hill_river( json, coord ) )
  local contents = assert( OG_HILLS_RIVER[hill_river] )
  return bool( contents.HILLS )
end

function M.has_mountains( json, coord )
  local hill_river = assert( M.hill_river( json, coord ) )
  local contents = assert( OG_HILLS_RIVER[hill_river] )
  return bool( contents.MOUNTAINS )
end

-----------------------------------------------------------------
-- PATH
-----------------------------------------------------------------
function M.set_visitor_nation( json, coord, nation )
  local nation_idx = M.nation_to_idx( nation )
  local visitor = assert( NATION_4BIT_SHORT[nation_idx] )
  local tile = M.lookup_grid( json.PATH, coord )
  assert( tile.visitor_nation )
  tile.visitor_nation = visitor
end

-- Returns the 1-based index.
function M.visitor_nation( json, coord )
  local tile = M.lookup_grid( json.PATH, coord )
  assert( tile.visitor_nation )
  for i, vis in ipairs( NATION_4BIT_SHORT ) do
    if vis == tile.visitor_nation then return i end
  end
  error( format( 'failed to look up index for visitor_nation=%s',
                 tile.visitor_nation ) )
end

function M.set_visitor_nation_if_empty( json, coord, nation )
  local tile = M.lookup_grid( json.PATH, coord )
  assert( tile.visitor_nation )
  if tile.visitor_nation == '  ' then
    M.set_visitor_nation( json, coord, nation )
  end
end

function M.region_id( json, coord )
  local tile = M.lookup_grid( json.PATH, coord )
  assert( tile.region_id )
  return assert( OG_REGION_ID_TO_INT[tile.region_id],
                 format( 'OG region_id not recognized: %s',
                         tostring( tile.region_id ) ) )
end

-- Is this water tile connected to sea lane (region 1). Must be a
-- water tile.
function M.is_water_region_1( json, coord )
  assert( M.is_water( json, coord ) )
  local tile = M.lookup_grid( json.PATH, coord )
  assert( tile.region_id )
  local region_id = assert( OG_REGION_ID_TO_INT[tile.region_id],
                            format(
                                'OG region_id not recognized: %s',
                                tostring( tile.region_id ) ) )
  return region_id == 1
end

-----------------------------------------------------------------
-- Finished.
-----------------------------------------------------------------
return M
