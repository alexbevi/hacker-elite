-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("playlist", "hacker-elite:menu-music", "")
  return nil
end

local function step(state, track)
  host.expect_music("start", "music/" .. track .. ".uni", 85 / 128, true)
  return host.music_step(state)
end

local function playlist()
  local state = ""
  for _, track in ipairs({"bluevalley", "serenity", "mystique", "a94final", "symphonic", "myst2"}) do
    state = step(state, track)
  end
  assert(step(state, "bluevalley") == step("", "bluevalley"))
  return nil
end

return { cases = cases, playlist = playlist }
