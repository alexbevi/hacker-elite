-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("launch_order", "hacker-elite:tasks.campaign-deferred", "")
  return nil
end

local function launch_order()
  host.expect_integer("visit", 1)
  host.expect_integer("visit", 2)
  host.expect_integer("visit", 3)
  return host.dispatch(3)
end

return {cases = cases, launch_order = launch_order}
