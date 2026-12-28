-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("form_input_default", "en", "", "", "", 12345, false)
  host.scenario("form_input_controls", "en", "form-input-controls", "", "", 12345, false)
  host.scenario("form_input_operation", "en", "form-input-operation", "", "", 12345, false)
  host.scenario("form_input_invalid", "en", "form-input-invalid", "", "", 12345, false)
  host.scenario("fallback_controls_first", "en", "fallback-controls-first", "", "", 12345, false)
  host.scenario("fallback_invalid", "en", "fallback-invalid", "", "", 12345, false)
  return nil
end

local function run(name)
  local filter = "linksscreen_filtertext"
  host.seed_saved_links(35)
  host.mouse("okbutton 0 0 127.0.0.1", false)
  assert(host.exists(filter))
  host.interact("hover", filter)
  host.foreign_text("foreign")
  assert(host.caption(filter) == "")
  local diagnostic = host.diagnostic()
  if name == "form_input_invalid" then
    assert(host.contains(diagnostic, "Invalid Desktop form route"), diagnostic)
  elseif name == "fallback_invalid" then
    assert(host.contains(diagnostic, "Invalid Desktop fallback input order"), diagnostic)
  else
    assert(diagnostic == "", diagnostic)
  end

  local first = "linksscreen_link 0"
  local controls_first = name == "fallback_controls_first"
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
  local want = name == "form_input_controls" and "" or "Fixture"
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
