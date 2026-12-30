-- SPDX-License-Identifier: GPL-3.0-or-later
local body, subtitle = "messagescreen_message", "messagescreen_subtitle"
local field = "passwordscreen_password"
local status = "Dial-up connection established.\nLocal number: 01234-567890\n\nThe evening shift uses this line."
local replacement = "This security lock is open. Systems on either side can communicate."

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function reload(name, failure)
  local path = host.lan_path()
  host.manifest(name)
  host.key("F5", false)
  assert(host.lan_path() == path)
  if failure then
    assert(host.modal() and host.contains(host.diagnostic(), failure), host.diagnostic())
    host.dismiss()
  else
    assert(not host.modal(), host.diagnostic())
  end
end

local function dialled()
  assert(not host.exists(field) and host.caption(body) ~= status)
  host.tick(host.exists("hud_lanview") and 899 or 1999)
  local partial = host.caption(body)
  assert(#partial > 0 and #partial < #status and string.sub(status, 1, #partial) == partial)
  host.tick(1)
  assert(host.caption(body) == status)
  return nil
end

local function enter_wired(layout)
  reload(layout)
  assert(host.caption(subtitle) == "Internal hub")
  reload("bad-access", "Expected a static label")
  reload("bad-arrival", "Invalid LAN arrival command for modem")
  assert(host.bounds(body, "x") == 72)
  click("hud_lanview")
  click("lansystem 7")
  click("lansystem 24")
  click("lan_connect")
end

local function wired()
  enter_wired("access")
  return nil
end

local function open_deferred()
  assert(host.caption(body) == replacement and not host.exists(field) and not host.permits("files.list"))
  click("lan_modem_password")
  return nil
end

local function deferred()
  enter_wired("defer-modem")
  assert(host.lan_node() == 24 and host.lan_path() == "3,7,24")
  return open_deferred()
end

local function defer_reset()
  reload("defer-reset")
  assert(host.caption(subtitle) == "Internal hub")
  return nil
end

local function reject_manual_reset(expected)
  local path, node = host.lan_path(), host.lan_node()
  click("hud_lanview")
  click("lan_cancel")
  local diagnostic = host.diagnostic()
  assert(host.modal() and diagnostic ~= "", "Failed Reset did not report a preparation error")
  if expected then assert(host.contains(diagnostic, expected), diagnostic) end
  assert(host.lan_path() == path and host.lan_node() == node, "Failed Reset published the entry path")
  assert(host.bounds("lan_title", "w") > 0 and not host.exists(field), "Failed Reset displaced the current map")
  host.dismiss()
  click("lan_title")
end

local function reset_rule_error()
  reload("bad-reset-rule")
  reject_manual_reset("fixture rejected LAN reset")
  return nil
end

local function reset_layout_error()
  reject_manual_reset()
  return nil
end

local function reset_opening_rollback()
  local path, node = host.lan_path(), host.lan_node()
  local page = host.control(body)
  click("hud_lanview")
  reload("bad-reset-action")
  click("lan_cancel")
  host.tick(1)
  local action_error = host.diagnostic()
  assert(host.modal() and host.contains(action_error, "LAN view action failed"), action_error)
  host.dismiss()
  assert(host.lan_path() == path and host.lan_node() == node and host.control(body) == page)
  assert(host.bounds("lan_title", "w") > 0 and not host.exists(field))

  reload("bad-reset-opening")
  click("lan_cancel")
  assert(host.modal() and host.contains(host.diagnostic(), "Fixture rejected reset opening"))
  assert(host.lan_path() == path and host.lan_node() == node and host.control(body) == page)
  assert(host.bounds("lan_title", "w") > 0 and not host.exists(field))
  host.dismiss()
  click("lan_title")
  click("fixture_open_locks")
  assert(host.modal() and host.contains(host.diagnostic(), "Fixture rejected reset opening"))
  assert(host.lan_path() == path and host.lan_node() == node and host.control(body) == page)
  assert(host.bounds("lan_title", "w") == 0 and not host.exists(field))
  host.dismiss()
  reload("reset-opening")
  assert(host.control(body) == page and host.bounds("lan_title", "w") == 0)
  return nil
end

local function reset_inspects_lock()
  assert(host.caption("lan_node_preview") == "Lock", host.caption("lan_node_preview"))
  return nil
end

local function manual_reset(replacement_opening)
  local bridge = "lansystem " .. host.lan_node()
  click("hud_lanview")
  if replacement_opening then click("lan_scale") end
  click("lan_cancel")
  assert(not host.modal(), host.diagnostic())
  assert(host.bounds("lan_title", "w") > 0 and host.bounds("lan_cancel", "w") == 0,
         "Reset did not reopen the map at its entry")
  if replacement_opening then
    assert(host.caption("lan_node_preview") == "Bridge", host.caption("lan_node_preview"))
    local viewport, node_width = 403, 85
    assert(host.bounds(bridge, "x") == 54 + (viewport - node_width) // 2)
    assert(host.caption("lan_scale") == "Fit map")
    click("lan_scale")
  end
  return nil
end

local function restore_status()
  reload("original")
  return nil
end

local function guarded(development)
  assert(host.caption("passwordscreen_maintitle") == "Modem")
  assert(host.caption("passwordscreen_subtitle") == "Password verification required")
  assert(host.exists(field) and not host.permits("files.list"))
  assert(host.bounds(body, "w") == 0)
  assert(host.caption(body) == (development and replacement or "This modem requires password verification."))
  return nil
end

local function retain()
  local target = host.control(field)
  click("hud_lanview")
  reload("bad-area", "Invalid LAN projection area")
  reload("original")
  click("lansystem 25")
  click("lan_connect")
  click("lan_title")
  assert(host.lan_node() == 25 and host.control(field) == target)
  reload("bad-field", "Missing stationary password field")
  assert(host.control(field) == target)
  guarded(true)
  return nil
end

local function accepted(development)
  assert(not host.exists(field) and not host.permits("files.list"))
  if development then
    assert(host.bounds(body, "x") == 72)
    assert(host.caption(body) == "Hub connection established. Incoming and outgoing links are active.")
    reload("original")
  end
  assert(host.bounds(body, "x") == 54 and host.caption(body) ~= status)
  host.tick(2000)
  assert(host.caption(body) == status)
  return nil
end

local function stage_arrival()
  click("hud_lanview")
  click("lansystem 7")
  click("lansystem 24")
  click("lansystem 25")
  click("lansystem 24")
  assert(host.lan_path() == "3,7,24,25" and host.lan_node() == 3)
end

local function prompt()
  stage_arrival()
  local epoch = host.access_epoch()
  click("lan_connect")
  assert(host.exists(field), "Default rule did not open the modem challenge")
  assert(host.lan_path() == "3,7,24" and host.lan_node() == 24)
  assert(host.access_epoch() > epoch and not host.permits("files.list"))
  return nil
end

local function pending()
  stage_arrival()
  click("lan_connect")
  assert(host.lan_node() == 24 and host.lan_path() == "3,7,24")
  assert(not host.exists(field) and not host.permits("files.list"))
  click("lan_modem_password")
  assert(host.exists(field), "Deferred modem challenge was lost")
  return nil
end

local function expect_arrival_failure(expected)
  local epoch, source, path = host.access_epoch(), host.lan_node(), host.lan_path()
  local password = host.exists(field) and host.control(field)
  click("lan_connect")
  host.tick(1)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, expected), diagnostic)
  assert(host.lan_node() == source and host.lan_path() == path and host.access_epoch() == epoch,
         "Rejected arrival changed the active node, staged route, or access epoch")
  assert(host.same_world() and host.exists("lan_connect"), "Rejected arrival changed the world or closed the map")
  assert((host.exists(field) and host.control(field)) == password, "Rejected arrival replaced the active challenge")
  host.dismiss()
end

local function invalid()
  stage_arrival()
  expect_arrival_failure("Invalid LAN arrival decision")
  return nil
end

local function provider_error()
  stage_arrival()
  expect_arrival_failure("fixture arrival failed")
  return nil
end

local function layout()
  stage_arrival()
  expect_arrival_failure("fixture modem layout rejected")
  return nil
end

local function parked_layout()
  assert(host.exists(field) and host.lan_node() == 15, "Expected the original Main Server challenge")
  click("hud_lanview")
  click("lan_back")
  click("lansystem 24")
  click("lansystem 25")
  click("lansystem 24")
  assert(host.lan_path() == "3,7,24,25")
  local original = host.control(field)
  expect_arrival_failure("fixture modem layout rejected")
  click("lan_title")
  assert(host.control(field) == original and host.caption("passwordscreen_maintitle") == "Main Server")
  return nil
end

return {
  dialled = dialled, wired = wired, deferred = deferred, defer_reset = defer_reset, open_deferred = open_deferred,
  guarded = guarded, retain = retain, accepted = accepted, restore_status = restore_status,
  prompt = prompt, pending = pending, invalid = invalid, error = provider_error,
  layout = layout, parked_layout = parked_layout,
  manual_reset = manual_reset, reset_opening_rollback = reset_opening_rollback,
  reset_inspects_lock = reset_inspects_lock, reset_rule_error = reset_rule_error, reset_layout_error = reset_layout_error,
}
