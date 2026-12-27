-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("login_preloads", "hacker-elite:remote-landing-audio", "")
  host.test("other_landings", "hacker-elite:remote-landing-audio", "")
  return nil
end

local function login_preloads()
  for site, landing in pairs({ internal = "userid", test = "welcome", mainframe = "challenges" }) do
    host.expect_text("cache", "login.wav")
    assert(host.step_text("handle", site, landing) == "")
  end
  return nil
end

local function other_landings()
  for site, landing in pairs({ gateway = "links", ["public-server"] = "about", bank = "public-menu" }) do
    assert(host.step_text("handle", site, landing) == "")
  end
  return nil
end

return { cases = cases, login_preloads = login_preloads, other_landings = other_landings }
