-- SPDX-License-Identifier: GPL-3.0-or-later
local topics = {
  introversion = {"overview", "review", "field-teams", "network", "multiplayer", "other"},
  andromeda = {"charter", "directory", "support"},
  protovision = {"briefing", "hints"},
  ["plot-personal"] = {"files", "mail"},
}

local function register(routes, index, reader)
  for site, rows in pairs(topics) do
    routes[site .. ".topic-index"] = index
    for _, id in ipairs(rows) do
      if site ~= "plot-personal" and not (site == "protovision" and id == "briefing") then
        routes[site .. ".topic." .. id] = reader
      end
    end
  end
end

return { rows = topics, register = register }
