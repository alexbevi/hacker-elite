-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("timeouts", "hacker-elite:frontend-redraw", "")
  return nil
end

local function timeouts()
  local redraw = host.frontend_redraw
  assert(not redraw("login", false, false, false, false, false, false))
  assert(redraw("login", true, false, false, false, false, false))
  for _, screen in ipairs({"loading", "connection", "boot", "terminal", "menu", "public"}) do
    assert(redraw(screen, false, false, false, false, false, false))
  end

  local function desktop(flags)
    return redraw("desktop", flags.animation or false, not flags.retired,
                  flags.connected or false, flags.phone or false,
                  flags.inspection or false, flags.tasks or false)
  end

  assert(not desktop({}))
  assert(not desktop({connected = true, phone = true}))
  assert(desktop({connected = true, phone = true, animation = true}))
  assert(desktop({connected = true}))
  assert(desktop({inspection = true}))
  assert(desktop({tasks = true}))
  assert(desktop({retired = true}))
  return nil
end

return {cases = cases, timeouts = timeouts}
