-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = {
  faith = "apply-faith",
  revelation = "replace-gateway",
}

local function allow(_, world_pending, terminal)
  return not (world_pending or terminal)
end

local function select_effect(kind, world_pending, terminal, after_tick)
  if not allow(kind, world_pending, terminal, after_tick) then return "" end
  return effects[kind] or ""
end

return {allow = allow, select = select_effect}
