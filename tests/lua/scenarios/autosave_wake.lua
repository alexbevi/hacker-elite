-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(variant)
  local interval = variant == "replacement" and 43 or 16
  local invalid = variant == "invalid"
  assert(host.pause_speed() == 0 and host.generation() == 1 and not host.pending())
  assert(host.wake_delay() == 500 and not host.failed(), "Idle frontend polled a save")
  assert(not host.redraw_on_timeout() and not host.take_redraw_request(), "Idle frontend requested a save frame")
  host.advance_to(62000)
  assert(host.pending() and host.generation() == 1 and host.stored_generation() == 1)
  local observed = host.wake_delay()
  assert(observed == interval and host.failed() == invalid,
         variant .. ": expected pending save delay " .. interval .. ", got " .. observed)
  assert(host.wake_delay() == interval, "Pending save changed its wake interval")
  assert(host.redraw_on_timeout() == (variant ~= "replacement"), "Pending save bypassed the redraw policy")
  host.complete_save(62001)
  assert(not host.pending() and host.pause_speed() == 0)
  assert(host.generation() == 2 and host.stored_generation() == 2, "Paused save did not publish")
  assert(host.take_redraw_request(), "Completing the save did not request a final frame")
  assert(not host.take_redraw_request() and not host.redraw_on_timeout(), "Completed save kept requesting frames")
  assert(host.wake_delay() == 500, "Completed save retained its wake deadline")
  return nil
end

local function cadence()
  assert(host.pause_speed() == 0 and host.generation() == 1)
  host.advance_to(1000)
  assert(not host.pending() and host.stored_generation() == 1)
  host.advance_to(4000)
  assert(host.pending() and host.stored_generation() == 1)
  host.complete_save(4001)
  assert(not host.failed() and host.generation() == 2 and host.stored_generation() == 2)

  host.advance_to(5000)
  assert(not host.pending() and host.generation() == 2, "The timer did not rebase after the first write")
  host.advance_to(29000)
  assert(host.pending())
  host.complete_save(29001)
  assert(not host.failed() and host.pause_speed() == 0 and host.stored_generation() == 3)
  return nil
end

return { run = function(variant)
  if variant == "cadence" then return cadence() end
  return run(variant)
end }
