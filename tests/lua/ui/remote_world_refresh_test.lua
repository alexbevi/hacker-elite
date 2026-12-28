-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("route", "hacker-elite:remote-world-refresh", "")
  return nil
end

local function route()
  assert(host.remote_world_refresh(true, false) == "personal-mail")
  assert(host.remote_world_refresh(false, true) == "remote-view")
  assert(host.remote_world_refresh(false, false) == "")
  return nil
end

return {cases = cases, route = route}
