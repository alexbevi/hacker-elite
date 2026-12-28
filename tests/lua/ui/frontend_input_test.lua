-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:frontend-input", "")
  return nil
end

local function routes()
  local operations = {
    loading = "onboarding.connect", login = "login", menu = "credits",
    public = "public-server.about", connection = "gateway.connect",
    boot = "gateway.startup", desktop = "", terminal = "report",
  }
  for _, screen in ipairs({"loading", "login", "menu", "public", "connection", "boot", "desktop", "terminal"}) do
    assert(host.frontend_route("event", screen, operations[screen]) == screen)
  end
  assert(host.frontend_route("close-request", "loading", operations.loading) == "close")
  assert(host.frontend_route("close-shortcut", "desktop", operations.desktop) == "close")
  assert(host.frontend_route("repeated-close-shortcut", "terminal", operations.terminal) == "ignore")
  return nil
end

return { cases = cases, routes = routes }
