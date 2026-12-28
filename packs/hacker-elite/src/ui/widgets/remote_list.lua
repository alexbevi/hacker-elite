-- SPDX-License-Identifier: GPL-3.0-or-later
local capacity = 15

local function close(id, tip)
  host.image(id, "close.tif", "close_h.tif", "close_c.tif", 421, 121, 13, 13, 100, "close", tip)
  host.blend_image()
end

local function band(slot, physical)
  local left, right = 0x081400, 0x081450
  if physical % 2 == 1 then left, right = right, left end
  host.band(slot, false, left, right, 0xffffff)
end

local function handle(state, action, can_close, index, count, current, can_scroll, close_route)
  if can_close and (action == "close" or (action == "escape" and current)) then
    host.command("close", close_route or "")
  elseif can_scroll and action == "scroll" and index >= 0 and index <= count - capacity then
    host.command("scroll", "")
  elseif action == "pick" and index >= 1 and index <= capacity then
    host.command("target", "")
  else
    return ""
  end
  return state
end

return { capacity = capacity, close = close, band = band, handle = handle }
