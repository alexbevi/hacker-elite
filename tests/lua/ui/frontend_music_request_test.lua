-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("transitions", "hacker-elite:frontend-music-request", "")
  return nil
end

local function transitions()
  assert(host.music_request("startup", "login"))
  assert(host.music_request("startup", "loading"))
  assert(host.music_request("loading", "login"))
  assert(host.music_request("login", "loading"))
  assert(host.music_request("desktop", "terminal"))
  assert(host.music_request("login", "terminal"))
  for _, screen in ipairs({"connection", "public", "boot", "desktop"}) do
    assert(host.music_request("login", screen))
    assert(host.music_request("startup", screen))
    assert(not host.music_request("loading", screen))
  end
  assert(not host.music_request("login", "menu"))
  return nil
end

return { cases = cases, transitions = transitions }
