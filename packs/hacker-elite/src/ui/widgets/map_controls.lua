-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:map."

local function transition()
  host.transition_sound("close.wav", 25)
end

local function route(options, connected, count, cursor)
  if not connected and not options.planned then count = 1 end
  local prefix = count
  if connected and cursor >= 0 and cursor < count and host.has_upgrade("HUD_MapShowTrace") then
    prefix = count - cursor
  end
  host.route_style(count, prefix, 0xffffff, 0xff0000, options.factor)
  return "form"
end

local function withRoute(compose, options)
  return function(state, part, ...)
    if part == "route" then return route(options, ...) end
    return compose(state, part, ...)
  end
end

return {
  withRoute = withRoute,
  key = key,
  disconnectLabel = key .. "disconnect.label",
  disconnectTip = key .. "disconnect.tooltip",
  transition = transition,
}
