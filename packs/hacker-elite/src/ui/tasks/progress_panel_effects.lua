-- SPDX-License-Identifier: GPL-3.0-or-later
local definitions = (...).progress_panel_definitions

local function handle(kind)
  return definitions.get(definitions.select(kind)).style.effects
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
