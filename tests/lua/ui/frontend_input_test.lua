-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:frontend-input", "")
  return nil
end

local function routes()
  for _, screen in ipairs({"loading", "login", "menu", "public", "connection", "boot", "desktop", "terminal"}) do
    assert(host.frontend_route("event", screen) == screen)
  end
  assert(host.frontend_route("close-request", "loading") == "close")
  assert(host.frontend_route("close-shortcut", "desktop") == "close")
  assert(host.frontend_route("repeated-close-shortcut", "terminal") == "ignore")
  return nil
end

return { cases = cases, routes = routes }
