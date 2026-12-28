-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("transitions", "hacker-elite:frontend-music-request", "")
  return nil
end

local function request(previous, current, previous_operation, current_operation)
  return host.music_request(previous, current, previous_operation or "", current_operation or "")
end

local function transitions()
  assert(request("startup", "login"))
  assert(request("startup", "loading"))
  assert(request("loading", "login"))
  assert(request("login", "loading"))
  assert(request("desktop", "terminal"))
  assert(request("login", "terminal"))
  for _, screen in ipairs({"connection", "public", "boot", "desktop"}) do
    assert(request("login", screen))
    assert(request("startup", screen))
    assert(not request("loading", screen))
  end
  assert(not request("login", "menu", "login", "credits"))
  assert(not request("menu", "menu", "welcome", "notice"))
  assert(not request("terminal", "terminal", "ending", "report"))
  return nil
end

return { cases = cases, transitions = transitions }
