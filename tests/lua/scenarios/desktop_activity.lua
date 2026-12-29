-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_tooltip(bundled, legacy)
  host.speed(0)
  host.update(2000)
  assert(not host.animating(), "Paused idle Desktop requested a frame")
  host.tooltip("Frame activity", 2001)
  assert(host.tooltip_animating() and host.animating() == bundled,
         "Desktop ignored the selected tooltip activity policy")
  if legacy then
    assert(host.tooltip_at(40, 300), "Desktop ignored the selected tooltip bounds")
    host.update(2027)
    assert(host.tooltip_caption() == "F" and host.tooltip_animating(),
           "Paused Desktop ignored the selected tooltip cadence")
  end
  host.update(4000)
  assert(not host.tooltip_animating() and not host.animating(), "Finished tooltip retained animation")
  host.speed(3)
  assert(host.animating() == (bundled or legacy), "Desktop ignored session-clock redraw selection")
  return nil
end

local function check_worker_wake(variant)
  local delay = variant == "desktop-worker-cadence" and 37 or 16
  local failed = variant == "desktop-bad-worker-cadence"
  local loan = host.loan()
  assert(host.running() and not host.animating(), "Quiet Desktop requested a clock redraw")
  host.update(1001)
  assert(host.worker_pending() and host.held(), "Running Desktop did not start a world worker")
  assert(not host.failed(), "Frontend evaluated worker cadence before the worker was pending")
  host.pause(1002)
  assert(not host.running() and not host.held() and host.worker_pending())
  assert(not host.animating() and not host.redraw(), "Quiet Desktop requested a paused worker redraw")
  local observed = host.wait_delay(1002)
  assert(observed == delay, variant .. ": expected paused worker delay " .. delay .. ", got " .. observed)
  assert(host.failed() == failed)
  assert(host.wait_delay(1002) == delay, "Repeated wake changed the accepted worker cadence")
  host.drain_worker(1003)
  assert(host.loan() == loan, "Paused worker published a detached update")
  assert(not host.worker_pending(), "Desktop retained its finished world worker")
  local idle = host.wait_delay(1010)
  assert(idle == 500, variant .. ": expected ordinary wake after worker completion, got " .. idle)
  return nil
end

return { check_tooltip = check_tooltip, check_worker_wake = check_worker_wake }
