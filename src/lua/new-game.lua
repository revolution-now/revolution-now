--[[ ------------------------------------------------------------
|
| new-game.lua
|
| Project: Revolution Now
|
| Created by dsicilia on 2022-05-22.
|
| Description: Creates a new game.
|
--]] ------------------------------------------------------------
local M = {}

-----------------------------------------------------------------
-- Imports.
-----------------------------------------------------------------
local freeze = require( 'util.freeze' )

-----------------------------------------------------------------
-- Globals.
-----------------------------------------------------------------
-- This, together with the LSP's warnings on accessing global
-- variables, will help to ensure that we 1) don't access global
-- variables accidentally, and 2) if we do then we need to de-
-- clare them here. This will ensure eagerly that the ones we ac-
-- cess do exist eagerly upon loading this module. As a result,
-- every variable referenced in this module is either a local or
-- a declared global.
local function global( name )
  return assert( _G[name], string.format(
                     'global name %s not found', name ) )
end

local config = global( 'config' )
local immigration = global( 'immigration' )
local price_group = global( 'price_group' )

-----------------------------------------------------------------
-- Aliases.
-----------------------------------------------------------------
local block_invalid_reads = freeze.block_invalid_reads

-----------------------------------------------------------------
-- Options
-----------------------------------------------------------------
function M.default_options()
  return block_invalid_reads{
    difficulty='conquistador',
    -- This determines which nations are enabled and some proper-
    -- ties. If initial ship position is null then the randomly
    -- generated one will be used.
    ordered_players={
      { nation='english', ship_pos=nil, control='inactive' },
      { nation='french', ship_pos=nil, control='inactive' },
      { nation='spanish', ship_pos=nil, control='inactive' },
      { nation='dutch', ship_pos=nil, control='inactive' },
    },
    map={}, -- use default map options.
  }
end

-----------------------------------------------------------------
-- Players State
-----------------------------------------------------------------
local function create_old_world_state( player )
  local old_world = ROOT.players.old_world[player.type]
  local settings = ROOT.settings
  -- Immigrants state.
  old_world.immigration.immigrants_pool[1] =
      immigration.pick_next_unit_for_pool( player, settings )
  old_world.immigration.immigrants_pool[2] =
      immigration.pick_next_unit_for_pool( player, settings )
  old_world.immigration.immigrants_pool[3] =
      immigration.pick_next_unit_for_pool( player, settings )

  -- Tax rate.
  old_world.taxes.tax_rate = 0
end

local function create_revolution_state( settings, player )
  -- Expeditionary force.
  local difficulty = settings.game_setup_options.difficulty
  local forces_conf =
      config.revolution.ref_forces.initial_forces[difficulty]
  local player_conf = player.revolution.expeditionary_force
  for k, v in pairs( forces_conf ) do player_conf[k] = v end
end

local function init_non_processed_goods_prices( options, players )
  -- Initializes the same commodity for all players to the same
  -- value.
  local init_commodity = function( comm )
    local min = config.market.price_behavior[comm].price_limits
                    .bid_price_start_min
    local max = config.market.price_behavior[comm].price_limits
                    .bid_price_start_max
    assert( min <= max )
    local bid_price = math.random( min, max )
    for _, o in ipairs( options.ordered_players ) do
      local player = players[o.nation]:value()
      local old_world = ROOT.players.old_world[player.type]
      old_world.market.commodities[comm].bid_price = bid_price
    end
  end

  init_commodity( 'food' )
  init_commodity( 'sugar' )
  init_commodity( 'tobacco' )
  init_commodity( 'cotton' )
  init_commodity( 'furs' )
  init_commodity( 'lumber' )
  init_commodity( 'ore' )
  init_commodity( 'silver' )
  init_commodity( 'horses' )
  -- Skip processed goods.
  init_commodity( 'trade_goods' )
  init_commodity( 'tools' )
  init_commodity( 'muskets' )
end

local function init_processed_goods_prices( options, players )
  -- This will create a price group object which will randomly
  -- initialize the starting volumes in the correct way and allow
  -- us to get the initial prices. Then we assign those same
  -- prices to all players.
  local group = price_group.ProcessedGoodsPriceGroup
                    .new_with_random_volumes()
  local eq_ask_prices = group:equilibrium_prices()
  for _, comm in ipairs{ 'rum', 'cigars', 'cloth', 'coats' } do
    for _, o in ipairs( options.ordered_players ) do
      local player = players[o.nation]:value()
      local old_world = ROOT.players.old_world[player.type]
      local c = old_world.market.commodities[comm]
      local spread = config.market.price_behavior[comm]
                         .price_limits.bid_ask_spread
      c.bid_price = eq_ask_prices[comm] - spread
      c.intrinsic_volume = 0 -- not used.
    end
    ROOT.players.global_market_state.commodities[comm]
        .intrinsic_volume = group:intrinsic_volume( comm )
  end
end

-- This needs to be done for all players together, since all of
-- their markets should start out with the same (random) prices.
local function init_prices( options )
  local players = ROOT.players.players
  init_non_processed_goods_prices( options, players )
  init_processed_goods_prices( options, players )
end

function M.create_players( options )
  local player
  for _, _ in ipairs( options.ordered_players ) do
    create_old_world_state( player )
    create_revolution_state( ROOT.settings, player )
  end
  init_prices( options )
end

return M
