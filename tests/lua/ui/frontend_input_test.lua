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
    assert(host.frontend_route("event", screen, operations[screen], "", false) == screen)
  end
  assert(host.frontend_route("close-request", "loading", operations.loading, "", false) == "close")
  assert(host.frontend_route("function-key", "desktop", operations.desktop, "F12", false) == "close")
  assert(host.frontend_route("function-key", "terminal", operations.terminal, "F12", true) == "ignore")
  assert(host.frontend_route("function-key", "desktop", operations.desktop, "F8", false) == "desktop")
  return nil
end

return { cases = cases, routes = routes }
