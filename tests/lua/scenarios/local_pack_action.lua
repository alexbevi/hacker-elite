-- SPDX-License-Identifier: GPL-3.0-or-later

local toolbar, request = "hud_hardware", "report_request"
local report_event = "pane-action-rules:report"

local function cases()
  host.scenario("local_pack_action", "en", "local-form", "pane-action-rules", "", 12345, false)
  host.scenario("local_pack_toolbar", "en", "local-form", "", "pane-action-rules", 12345, false)
  host.scenario("pane_refresh_identity", "en", "local-form", "", "pane-action-rules", 12345, false)
  host.scenario("pane_refresh_policy", "en", "local-form", "", "pane-action-rules", 12345, false)
  return nil
end

local function click(id)
  host.mouse(id, false)
end

local function run_action()
  click("okbutton 0 0 127.0.0.1")
  host.tick(1000)
  host.set("speed", 0)
  click(toolbar)
  assert(host.caption(request) == "Request report")
  local record, disk = host.record(), host.disk()
  local control = host.control(request)
  for _, action in ipairs({"unknown", "foreign", "rollback"}) do
    click("report_" .. action)
    local diagnostic = host.diagnostic()
    assert(host.modal() and diagnostic ~= "", action)
    if action == "rollback" then
      assert(host.contains(diagnostic, "Report rejected after scheduling"), diagnostic)
    end
    assert(host.record() == record and host.disk() == disk, action)
    assert(host.control(request) == control)
    host.dismiss()
  end

  host.activate(request)
  click(toolbar)
  assert(not host.exists(request) and host.record() == record, "A retired pane submitted its action")
  click(toolbar)
  local active = host.control(request)
  host.activate_retired(control)
  host.point_at(request)
  assert(host.record() == record and host.control(request) == active)

  click(request)
  assert(host.deadline(report_event) == host.fact("date") + 1 and host.record() ~= record)
  assert(host.control(request) == active and not host.modal())
  assert(host.fact("messages") == 1 and host.disk() == disk)
  host.set("speed", 1)
  host.save()
  return nil
end

local function resume()
  local disk = host.disk()
  local deadline = host.deadline(report_event)
  assert(host.fact("messages") == 1 and host.fact("date") + 1 == deadline)
  host.clock(1001)
  host.tick(0)
  assert(host.fact("date") == deadline and host.fact("messages") == 1, "Report ran at the deadline")
  for _ = 1, 3 do
    host.clock(1001)
    host.tick(0)
    if host.fact("messages") == 2 then break end
  end
  local diagnostic = host.diagnostic()
  assert(host.fact("date") > deadline and host.fact("messages") == 2 and diagnostic == "",
    ("Report delivery at %d after deadline %d with %d messages: %s"):format(
      host.fact("date"), deadline, host.fact("messages"), diagnostic))
  click("hud_message 1")
  host.advance(1000)
  assert(host.caption("email_subject") == "Subject : Requested report")
  assert(host.contains(host.caption("email_body box"), "The requested report is ready."))
  host.clock(1001)
  host.tick(0)
  assert(host.fact("messages") == 2 and host.disk() == disk and host.diagnostic() == "")
  return nil
end

local function reload_toolbar(manifest)
  host.manifest(manifest)
  host.key("Ctrl+Alt+F5", false)
end

local function icon_selected(id)
  host.advance(1)
  local x, y = host.bounds(id, "x"), host.bounds(id, "y")
  return host.rgb(x + 1, y + 1) == 0x00dc00
end

local function run_toolbar()
  click("okbutton 0 0 127.0.0.1")
  host.tick(1000)
  host.set("speed", 0)
  local report, history = "hud_pack_report", "hud_pack_history"
  assert(not host.exists(report))
  reload_toolbar("toolbar")
  local initial = host.diagnostic()
  assert(host.exists(report) and host.exists(history) and initial == "", initial)
  click(report)
  local open_request = host.control(request)
  assert(icon_selected(report) and not icon_selected(history))

  reload_toolbar("toolbar-omitted")
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Selected pack pane is absent"), diagnostic)
  assert(host.control(request) == open_request and icon_selected(report))
  host.dismiss()

  reload_toolbar("toolbar-edited")
  assert(host.diagnostic() == "" and host.control(request) == open_request)
  assert(host.bounds(report, "x") == 329 and icon_selected(report) and not icon_selected(history))
  click(request)
  assert(host.deadline(report_event) == host.fact("date") + 1 and not host.modal())

  click(history)
  assert(host.exists("report_history") and not host.exists(request))
  assert(icon_selected(history) and not icon_selected(report))
  click(history)
  assert(not host.exists("report_history") and not icon_selected(history))
  click("hud_sendmail")
  assert(host.exists("sendmail_body box") and not host.modal())
  click("hud_sendmail")
  assert(not host.exists("sendmail_body box"))
  assert(host.diagnostic() == "")
end

local function run_refresh()
  click("okbutton 0 0 127.0.0.1")
  host.tick(1000)
  host.set("speed", 0)
  local caption = "timed_caption"

  click("hud_pack_history")
  assert(host.caption(caption) == "")
  host.tick(1000)
  assert(host.caption(caption) == "", "The replacement deferred the History pane")

  click("hud_pack_report")
  assert(host.caption(caption) == "")
  host.tick(1000)
  assert(host.caption(caption) == "Requested report")

  click("hud_sendmail")
  assert(host.exists("sendmail_body box"))
  host.tick(1000)
  assert(host.diagnostic() == "")
end

local function run(name)
  if name == "pane_refresh_identity" or name == "pane_refresh_policy" then
    run_refresh()
    if name == "pane_refresh_policy" then
      click("hud_sendmail")
      click("hud_pack_history")
      local caption = host.control("timed_caption")
      host.write_lua_source("refresh", 'return {phase = function() return "unknown" end}')
      host.key("F5", false)
      local diagnostic = host.diagnostic()
      assert(host.control("timed_caption") == caption and host.contains(diagnostic, "Invalid local form refresh phase"), diagnostic)
      if host.modal() then host.dismiss() end
      host.write_lua_source("refresh", 'return {phase = function() return "before-layout" end}')
      host.key("F5", false)
      diagnostic = host.diagnostic()
      assert(host.control("timed_caption") ~= caption and diagnostic == "", diagnostic)
      host.tick(1000)
      assert(host.caption("timed_caption") == "Requested report", "The reloaded pane kept its old refresh phase")
    end
    return nil
  end
  if name == "local_pack_toolbar" then
    run_toolbar()
    return nil
  end
  return run_action()
end

return {cases = cases, run = run, resume = resume}
