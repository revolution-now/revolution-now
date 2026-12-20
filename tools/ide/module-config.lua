--[[-------------------------------------------------------------
--                      Loads a config module.
--]] -------------------------------------------------------------
local M = {}

-----------------------------------------------------------------
-- Imports.
-----------------------------------------------------------------
local util = require( 'ide.util' )
local LU = require( 'ide.layout-util' )

-----------------------------------------------------------------
-- Aliases.
-----------------------------------------------------------------
local match = string.match
local format = string.format
local vsplit = LU.vsplit
local hsplit = LU.hsplit

-----------------------------------------------------------------
-- Private Functions.
-----------------------------------------------------------------
local function rcl_path( stem )
  local name
  local function rcl()
    return format( 'config/rcl/%s.rcl', name )
  end
  name = match( stem, '^config/(.*)$' )
  if name then return rcl() end
  name = match( stem, '.*/config%-(.*)$' )
  if name then return rcl() end
end

local function files( stem )
  local F = {}
  F.cpp = format( 'src/%s.cpp', stem )
  F.hpp = format( 'src/%s.hpp', stem )
  F.rds = format( 'src/%s.rds', stem )
  F.rcl = rcl_path( stem )
  return F
end

local function layout_wide( stem )
  local F = files( stem )
  -- LuaFormatter off
  return vsplit {
    F.rds,
    F.hpp,
    F.cpp,
    F.rcl,
  }
  -- LuaFormatter on
end

local function layout_narrow( stem )
  local F = files( stem )
  -- LuaFormatter off
  return vsplit {
    F.rds,
    hsplit {
      F.hpp,
      F.cpp,
    },
    F.rcl,
  }
  -- LuaFormatter on
end

-----------------------------------------------------------------
-- Public API.
-----------------------------------------------------------------
function M.matches( stem ) return rcl_path( stem ) ~= nil end

function M.create( stem )
  if util.is_wide() then
    return layout_wide( stem )
  else
    return layout_narrow( stem )
  end
end

return M
