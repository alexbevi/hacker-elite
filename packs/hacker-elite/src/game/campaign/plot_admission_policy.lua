-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_rule(requests_filter)
  if requests_filter then return "hacker-elite:world.plot-scene-admission" end
  return "admit-all"
end

return {select = select_rule}
