-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("form_input_default", "en", "", "", "", 12345, false)
  host.scenario("form_input_controls", "en", "form-input-controls", "", "", 12345, false)
  host.scenario("form_input_operation", "en", "form-input-operation", "", "", 12345, false)
  host.scenario("form_input_invalid", "en", "form-input-invalid", "", "", 12345, false)
  host.scenario("form_input_recovery", "en", "form-input-recovery", "", "", 12345, false)
  host.scenario("form_input_recovery_invalid", "en", "form-input-recovery-invalid", "", "", 12345, false)
  host.scenario("fallback_controls_first", "en", "fallback-controls-first", "", "", 12345, false)
  host.scenario("fallback_recovery_controls_first", "en", "fallback-recovery-controls-first", "", "", 12345, false)
  host.scenario("form_input_reload", "en", "", "", "form-input-development", 12345, false)
  host.scenario("fallback_invalid", "en", "fallback-invalid", "", "", 12345, false)
  return nil
end

local function run_reload(filter)
  local function reload()
    host.key("Shift+Alt+F5", false)
    return host.diagnostic()
  end

  host.interact("hover", filter)
  host.text_input("before")
  assert(host.caption(filter) == "before")
  host.write_lua_source("form_input", [[return {route = function(owner, _, _, modal)
    assert(not modal, "Form received a modal control event")
    return owner == "links" and "controls" or "form"
  end}]])
  host.write_lua_source("fallback_input", [[return {order = function() return "controls form" end}]])
  host.write_lua_source("input_followup", [[return {order = function() return "composer-focus tutorial-pointer" end}]])

  host.mouse("hud_sendmail", true)
  assert(reload() == "" and not host.exists("sendmail_body box") and not host.modal())
  host.mouse("hud_sendmail", false)
  assert(host.exists("sendmail_body box"), "The held release lost its original control")
  host.mouse("hud_sendmail", false)
  host.point_at(filter)
  host.text_input("-held")
  assert(host.caption(filter) == "before-held", "Input routing changed while a press was held")

  local accepted = reload()
  assert(accepted == "" and not host.modal(), accepted)
  host.text_input("-blocked")
  assert(host.caption(filter) == "before-held", "Links reused the old route for the same inputs")
  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  host.mouse("msgbox_close", false)
  assert(not host.modal() and host.diagnostic() == "", "The reloaded fallback let the form claim a modal control")

  host.write_lua_source("form_input", [[return {route = function() return "unavailable" end}]])
  local bad_route = reload()
  assert(host.modal() and host.contains(bad_route, "Unavailable Desktop form delivery"), bad_route)
  host.dismiss()
  host.point_at(filter)
  host.text_input("-blocked")
  assert(host.caption(filter) == "before-held")

  host.write_lua_source("form_input", [[return {route = function() return "form" end}]])
  host.write_lua_source("form_input_recovery", [[return {route = function() return "unavailable" end}]])
  local bad_recovery = reload()
  assert(host.modal() and host.contains(bad_recovery, "desktop-form-input-recovery"), bad_recovery)
  host.dismiss()
  host.point_at(filter)
  host.text_input("-blocked")
  assert(host.caption(filter) == "before-held", "The invalid recovery accepted the candidate form route")

  host.write_lua_source("form_input_recovery", [[return {route = function() return "form" end}]])
  host.write_lua_source("input_order_policy", [[return {complete = function()
    return "composer-focus composer-focus"
  end}]])
  local bad_completion = reload()
  assert(host.modal() and host.contains(bad_completion, "desktop-input-followup") and
    host.contains(bad_completion, "Unknown or repeated Desktop operation"), bad_completion)
  host.dismiss()
  host.point_at(filter)
  host.text_input("-blocked")
  assert(host.caption(filter) == "before-held", "The invalid completion accepted the candidate form route")

  host.write_lua_source("input_order_policy", [[return (...).desktop_input_order]])
  host.write_lua_source("input_followup", [[return {order = function() return "composer-focus tutorial-pointer consume-actions" end}]])
  local bad_order = reload()
  assert(host.modal() and host.contains(bad_order, "desktop-input-followup"), bad_order)
  host.dismiss()
  host.point_at(filter)
  host.text_input("-blocked")
  assert(host.caption(filter) == "before-held", "The invalid follow-up accepted the candidate form route")
  assert(host.diagnostic() == "")
  return nil
end

local function run(name)
  local filter = "linksscreen_filtertext"
  host.seed_saved_links(35)
  host.mouse("okbutton 0 0 127.0.0.1", false)
  assert(host.exists(filter))
  if name == "form_input_reload" then return run_reload(filter) end
  host.interact("hover", filter)
  host.foreign_text("foreign")
  assert(host.caption(filter) == "")
  local diagnostic = host.diagnostic()
  local recovery = name == "form_input_recovery" or name == "form_input_recovery_invalid"
  if name == "form_input_invalid" or recovery then
    assert(host.contains(diagnostic, "Invalid Desktop form route"), diagnostic)
    if name == "form_input_recovery_invalid" then
      assert(host.contains(diagnostic, "desktop-form-input-recovery"), diagnostic)
    end
  elseif name == "fallback_invalid" or name == "fallback_recovery_controls_first" then
    assert(host.contains(diagnostic, "Invalid Desktop fallback input order"), diagnostic)
    if name == "fallback_invalid" then
      assert(host.contains(diagnostic, "Invalid Desktop input preparation order") and
        host.contains(diagnostic, "Invalid Desktop input follow-up order"), diagnostic)
    end
  else
    assert(diagnostic == "", diagnostic)
  end

  local first = "linksscreen_link 0"
  local controls_first = name == "fallback_controls_first" or name == "fallback_recovery_controls_first"
  local initial_row = host.caption(first)
  if controls_first then
    host.mouse("scrollbar linksscreen_scroll", true)
    host.point_at("scrolldown linksscreen_scroll")
    assert(host.caption(first) ~= initial_row, "Shared controls swallowed scrollbar drag motion")
    host.point_at("scrollup linksscreen_scroll")
    assert(host.caption(first) == initial_row, "Scrollbar drag did not return to the first row")
  end
  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  if not controls_first then
    host.text_input("blocked")
  end
  assert(host.modal() and host.caption(filter) == "")
  host.mouse("msgbox_close", false)
  assert(not host.modal(), "Shared controls did not dismiss the modal")
  if controls_first then
    host.move_pointer(-8, 460)
    assert(host.caption(first) == initial_row, "Modal release left the Links scrollbar dragging")
  end
  host.point_at(filter)
  host.text_input("Fixture")
  local want = (name == "form_input_controls" or recovery) and "" or "Fixture"
  assert(host.caption(filter) == want)
  if name == "form_input_operation" then
    host.set("speed", 1)
    host.key("Return", false)
    assert(host.caption(first) == initial_row, "The operation's Enter route submitted the filter")
    host.mouse("linksscreen_filter", false)
    assert(host.caption(first) == "", "The checked Filter command did not apply the query")
  end
  assert(host.diagnostic() == "")
  return nil
end

return {cases = cases, run = run}
