-- SPDX-License-Identifier: GPL-3.0-or-later

local tracks = {
  "music/bluevalley.uni",
  "music/serenity.uni",
  "music/mystique.uni",
  "music/a94final.uni",
  "music/symphonic.uni",
  "music/myst2.uni",
}

local function handle(state)
  local index = (tonumber(state) or 0) % #tracks + 1
  host.start(tracks[index], 85 / 128, true)
  return tostring(index)
end

return { handle = handle }
