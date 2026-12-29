-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(variant)
  local interval = variant == "replacement" and 43 or 16
  local invalid = variant == "invalid"
  assert(host.pause_speed() == 0 and host.generation() == 1 and not host.pending())
  assert(host.wake_delay() == 500 and not host.failed(), "Idle frontend polled a save")
  host.dispatch_save()
  assert(host.pending() and host.generation() == 1 and host.stored_generation() == 1)
  local observed = host.wake_delay()
  assert(observed == interval and host.failed() == invalid,
         variant .. ": expected pending save delay " .. interval .. ", got " .. observed)
  assert(host.wake_delay() == interval, "Pending save changed its wake interval")
  host.complete_save()
  assert(not host.pending() and host.pause_speed() == 0)
  assert(host.generation() == 2 and host.stored_generation() == 2, "Paused save did not publish")
  assert(host.wake_delay() == 500, "Completed save retained its wake deadline")
  return nil
end

return { run = run }
