-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("timeouts", "hacker-elite:frontend-redraw", "")
  host.test("input_wakes", "hacker-elite:frontend-input-redraw", "")
  return nil
end

local function timeouts()
  local redraw = host.frontend_redraw
  local operations = {
    loading = "onboarding.connect", connection = "gateway.connect", boot = "gateway.startup",
    terminal = "report", menu = "credits", public = "public-server.about",
  }
  assert(not redraw("login", false, false, false, false, false, false, "login", false, false))
  assert(redraw("login", true, false, false, false, false, false, "login", false, false))
  for screen, operation in pairs(operations) do
    assert(redraw(screen, false, false, false, false, false, false, operation, false, false))
  end

  local function desktop(flags)
    return redraw("desktop", flags.animation or false, not flags.retired,
                  flags.connected or false, flags.remote_on_demand or false,
                  flags.inspection or false, flags.tasks or false, "",
                  flags.save_pending or false, flags.save_completed or false)
  end

  assert(not desktop({}))
  assert(not desktop({connected = true, remote_on_demand = true}))
  assert(desktop({connected = true, remote_on_demand = true, animation = true}))
  assert(desktop({connected = true}))
  assert(desktop({inspection = true}))
  assert(desktop({tasks = true}))
  assert(desktop({retired = true}))
  assert(desktop({save_pending = true}))
  assert(desktop({save_completed = true}))
  return nil
end

local function input_wakes()
  local redraw = host.frontend_redraw
  assert(not redraw("menu", false, false, false, false, false, false, "notice", false, false))
  assert(redraw("login", true, false, false, false, false, false, "login", false, false))
  assert(not redraw("desktop", false, true, true, false, false, true, "desktop", true, false))
  return nil
end

return {cases = cases, timeouts = timeouts, input_wakes = input_wakes}
