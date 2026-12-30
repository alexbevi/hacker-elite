-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-frame"
  host.test("active", target, "")
  host.test("retired_after_world", target, "")
  return nil
end

local function active()
  host.expect_service("presentation_timers", true)
  host.expect_service("update_world", true)
  host.expect_service("update_presentation", true)
  host.expect_service("service_desktop", true)
  assert(host.service_tick() == "updated")
  return nil
end

local function retired_after_world()
  host.expect_service("presentation_timers", true)
  host.expect_service("update_world", false)
  assert(host.service_tick() == "retired")
  return nil
end

return { cases = cases, active = active, retired_after_world = retired_after_world }
