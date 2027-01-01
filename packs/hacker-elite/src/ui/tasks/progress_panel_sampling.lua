-- SPDX-License-Identifier: GPL-3.0-or-later

local definitions = (...).progress_panel_definitions

local function select(kind)
  local tool = definitions.get(definitions.select(kind))
  local sampling = assert(tool.style.sampling, "Progress panel does not support motion")
  return sampling
end

return {select = select}
