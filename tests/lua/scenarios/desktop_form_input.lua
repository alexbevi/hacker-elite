-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("form_input_default", "en", "", "", "", 12345, false)
  host.scenario("form_input_controls", "en", "form-input-controls", "", "", 12345, false)
  host.scenario("form_input_invalid", "en", "form-input-invalid", "", "", 12345, false)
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
  else
    assert(diagnostic == "", diagnostic)
  end

  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  host.text_input("blocked")
  assert(host.modal() and host.caption(filter) == "")
  host.mouse("msgbox_close", false)
  assert(not host.modal(), "Shared controls did not dismiss the modal")
  host.interact("hover", filter)
  host.text_input("Fixture")
  local want = name == "form_input_controls" and "" or "Fixture"
  assert(host.caption(filter) == want)
  assert(host.diagnostic() == "")
  return nil
end

return {cases = cases, run = run}
