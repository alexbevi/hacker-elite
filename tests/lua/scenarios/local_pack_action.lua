-- SPDX-License-Identifier: GPL-3.0-or-later

local toolbar, request = "hud_hardware", "report_request"

local function cases()
  host.scenario("local_pack_action", "en", "local-form", "pane-action-rules", "", 12345, false)
  return nil
end

local function click(id)
  host.mouse(id, false)
end

local function run()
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
  assert(host.deadline("pack") == host.fact("date") + 1 and host.record() ~= record)
  assert(host.control(request) == active and not host.modal())
  assert(host.fact("messages") == 1 and host.disk() == disk)
  host.set("speed", 1)
  host.save()
  return nil
end

local function resume()
  local disk = host.disk()
  local deadline = host.deadline("pack")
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

return {cases = cases, run = run, resume = resume}
