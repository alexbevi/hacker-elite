-- SPDX-License-Identifier: GPL-3.0-or-later
local topics = {
  introversion = {"overview", "review", "field-teams", "network", "multiplayer", "other"},
  andromeda = {"charter", "directory", "support"},
  protovision = {"briefing", "hints"},
  ["plot-personal"] = {"files", "mail"},
}

local function operation(site, phase, topic)
  if not topics[site] then return "" end
  if phase == "welcome" then return site .. ".public-welcome" end
  if phase == "index" then return site .. ".topic-index" end
  if phase == "exercise" and site == "protovision" then return "protovision.exercise" end
  if phase == "topic" and topic and topic ~= "" then return site .. ".topic." .. topic end
  return ""
end

local function register(routes, index, reader)
  for site, rows in pairs(topics) do
    routes[operation(site, "index")] = index
    for _, id in ipairs(rows) do
      if site ~= "plot-personal" then
        routes[operation(site, "topic", id)] = reader
      end
    end
  end
end

return { rows = topics, operation = operation, register = register }
