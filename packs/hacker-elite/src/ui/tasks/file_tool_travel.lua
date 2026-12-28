-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function compose(capability, title_x, title_y, border_x, border_y, progress_x, progress_y, close_x, close_y)
  if capability ~= "defrag" then host.move_duration(1000) end
  host.move_offset("border", border_x - title_x, border_y - title_y)
  host.move_offset("progress", progress_x - title_x, progress_y - title_y)
  host.move_offset("close", close_x - title_x, close_y - title_y)
  return "travel"
end

return {open = empty, handle = empty, compose = compose}
