-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("early_input_default", "en", "", "", "", 12345, false)
  host.scenario("early_input_composer", "en", "early-input-composer", "", "", 12345, false)
  host.scenario("local_input_composer", "en", "local-input-composer", "", "", 12345, false)
  host.scenario("local_input_invalid", "en", "local-input-invalid", "", "", 12345, false)
  host.scenario("local_input_reload", "en", "", "", "local-input-development", 12345, false)
  host.scenario("early_remote_controls", "en", "early-remote-controls", "", "", 12345, false)
  host.scenario("early_remote_operation", "en", "early-remote-operation", "", "", 12345, false)
  host.scenario("early_remote_invalid", "en", "early-remote-invalid", "", "", 12345, false)
  host.scenario("early_input_reload", "en", "", "", "early-input-development", 12345, false)
  host.scenario("early_input_duplicate", "en", "early-input-duplicate", "", "", 12345, false)
  return nil
end

local function run_remote_operation()
  local body = "sendmail_body box"
  host.set("speed", 0)
  host.mouse("hud_sendmail", false)
  host.interact("hover", body)
  host.text_input("draft")
  host.key("Return", false)
  assert(host.caption(body) == "draft\n")

  host.mouse("next_gateway_form", false)
  local started = "okbutton 7 0 127.0.0.1"
  assert(host.exists(started))
  host.interact("hover", body)
  host.key("Return", false)
  assert(host.exists(started) and host.caption(body) == "draft\n",
    "The new gateway form must use its own paused Enter route")
  assert(host.diagnostic() == "")
  return nil
end

local function run_local_reload()
  local body = "sendmail_body box"
  host.mouse("hud_sendmail", false)
  host.interact("hover", body)
  host.text_input("draft")
  assert(host.caption(body) == "draft")

  host.write_lua_source("layout", 'return {route = function() return "unknown" end}')
  host.key("Shift+Alt+F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "desktop-local-form-input") and
    host.contains(diagnostic, "Unknown local input slot"), diagnostic)
  host.dismiss()
  host.interact("hover", body)
  host.key("Return", false)
  assert(host.caption(body) == "draft\n", "The rejected route changed Compose input priority")

  host.write_lua_source("layout", 'return {route = function() return "" end}')
  host.key("Shift+Alt+F5", false)
  diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  host.text_input("blocked")
  assert(host.caption(body) == "draft\n", "The accepted route did not take effect")
  return nil
end

local function run(name)
  if name == "early_remote_operation" then return run_remote_operation() end
  if name == "local_input_reload" then return run_local_reload() end
  local diagnostic = host.diagnostic()
  if name == "early_input_duplicate" then
    assert(host.contains(diagnostic, "Invalid Desktop early input order"), diagnostic)
  else
    assert(diagnostic == "", diagnostic)
  end

  local gateway = "okbutton 0 0 127.0.0.1"
  local body = "sendmail_body box"
  assert(host.exists(gateway))
  host.mouse("hud_sendmail", false)
  host.interact("hover", body)
  host.text_input("draft")
  assert(host.caption(body) == "draft")
  if name == "local_input_invalid" then
    diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, "Invalid Desktop local form route"), diagnostic)
  end
  host.key("Return", true)
  assert(host.exists(gateway) and host.caption(body) == "draft")
  if name == "early_remote_invalid" then
    diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, "Invalid Desktop early remote form route"), diagnostic)
  end

  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  host.key("Return", false)
  assert(host.modal() and host.exists(gateway) and host.caption(body) == "draft")
  if name == "early_input_reload" then
    host.write_lua_source("layout", [[return {order = function()
      return "composer-enter file-tool ip-lookup remote-page composer-edit "
        .. "public-form computer-menu public-service password"
    end}]])
    host.key("Shift+Alt+F5", false)
    assert(host.modal() and host.diagnostic() == "")
  end
  host.dismiss()
  host.interact("hover", body)
  if name == "early_input_reload" then
    host.key("Return", false)
    assert(host.caption(body) == "draft", "The modal allowed an input reload")
    host.interact("hover", body)
    host.key("Shift+Alt+F5", false)
    local error = host.diagnostic()
    assert(not host.modal() and error == "", error)
  end
  host.key("Return", false)
  if name == "early_input_composer" or name == "early_input_reload" or name == "local_input_composer" or
      name == "early_remote_controls" or name == "early_remote_invalid" then
    assert(host.exists(gateway) and host.caption(body) == "draft\n")
  else
    assert(host.exists(gateway) and host.caption(body) == "draft")
  end

  if name == "local_input_composer" then
    host.preedit("pending", 0, 0)
    host.focus_lost()
    host.text_input("ignored")
    assert(host.caption(body) == "draft\n", "Focus loss left the composer accepting text")
  end

  host.mouse("hud_sendmail", false)
  assert(not host.exists(body), "Early routing swallowed an unhandled click")
  assert(host.diagnostic() == "")
  return nil
end

return {cases = cases, run = run}
