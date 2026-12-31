-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function compose(_, width, height)
  local inset = 5
  host.place_caption(inset, 9, inset, 0, width - inset, height, false)
  return "caption-placement"
end

return {open = empty, handle = empty, compose = compose}
