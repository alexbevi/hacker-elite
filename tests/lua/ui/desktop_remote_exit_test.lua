-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:desktop-remote-exit", "")
  return nil
end

local function routes()
  assert(host.remote_exit("menu") == "menu")
  assert(host.remote_exit("disconnect") == "disconnect")
  return nil
end

return { cases = cases, routes = routes }
