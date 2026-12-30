-- SPDX-License-Identifier: GPL-3.0-or-later

local status = "securityscreen_systemstatus 0"

local function click(control)
  host.mouse(control, true)
  host.mouse(control, false)
end

local function open()
  click("menuscreentext 1 5 192.2.1.1")
  assert(host.caption(status) == "Enabled")
end

local function denied()
  local before = host.world()
  open()
  click(status)
  assert(host.modal() and host.diagnostic() == "")
  assert(host.caption(status) == "Enabled" and host.world() == before)
  return nil
end

local function toggle(expect_trace)
  local principal = host.principal()
  open()
  host.stop_trace()
  assert(not host.tracing())
  click("securityscreen_systemlevel 0")
  assert(host.caption(status) == "Enabled", "Passive level became actionable")

  assert(host.stage_toggle(0))
  click(status)
  assert(host.caption(status) == "Disabled" and not host.enabled(0))
  assert(host.tracing() == expect_trace)
  local disabled = host.world()
  assert(not host.commit_staged_toggle() and host.world() == disabled, "Stale toggle changed the world")
  assert(not host.saved_enabled(0), "Save lost the disabled device flag")

  host.stop_trace()
  click(status)
  assert(host.caption(status) == "Enabled" and host.enabled(0) and host.tracing())
  assert(host.principal() == principal, "Toggle changed the administrator grant")
  return nil
end

local function default()
  return toggle(false)
end

local function replacement()
  return toggle(true)
end

return {default = default, denied = denied, replacement = replacement}
