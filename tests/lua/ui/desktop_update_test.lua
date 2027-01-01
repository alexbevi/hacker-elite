-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-update"
  host.test("finance", target, "")
  host.test("inspection", target, "")
  host.test("memory", target, "")
  host.test("paused_game_forms", target, "")
  host.test("paused_readers_and_composer", target, "")
  host.test("registered_form", target, "")
  host.test("default_form_phases", "hacker-elite:desktop-local-form-refresh", "")
  return nil
end

local function check(form_phase, phases, running, expanded, layout, remote_first)
  host.stub_text("local_form_update_phase", form_phase)
  for _, phase in ipairs(phases) do
    host.expect_call(phase)
  end
  assert(host.presentation_tick(running, expanded, layout, remote_first) == "updated")
  return nil
end

local function finance()
  return check("before-layout", {
    "hud", "compact_map", "launcher", "update_local_form", "gateway_layout",
    "links", "public_form", "remote", "lan", "bank_account"
  }, true, false, false, true)
end

local function inspection()
  return check("before-layout", {
    "hud", "launcher", "update_local_form", "gateway_layout", "public_form", "lan", "remote", "bank_account"
  }, false, false, true, false)
end

local function memory()
  return check("after-layout-running", {
    "hud", "launcher", "gateway_layout", "update_local_form",
    "links", "public_form", "lan", "remote", "bank_account"
  }, true, false, true, false)
end

local function paused_game_forms()
  check("before-layout", {
    "hud", "expanded_map", "launcher", "update_local_form", "gateway_layout", "public_form", "lan", "remote", "bank_account"
  }, false, true, false, false)
  for _, form in ipairs({ "", "after-layout-running" }) do
    check(form, {
      "hud", "expanded_map", "launcher", "gateway_layout", "public_form", "lan", "remote", "bank_account"
    }, false, true, false, false)
  end
  return nil
end

local function paused_readers_and_composer()
  return check("after-layout", {
    "hud", "expanded_map", "launcher", "gateway_layout", "update_local_form",
    "public_form", "lan", "remote", "bank_account"
  }, false, true, false, false)
end

local function registered_form()
  check("after-remote", {
    "hud", "compact_map", "launcher", "gateway_layout", "links", "public_form",
    "remote", "lan", "bank_account", "update_local_form"
  }, true, false, false, true)
  return check("after-remote", {
    "hud", "expanded_map", "launcher", "gateway_layout", "public_form",
    "lan", "remote", "bank_account", "update_local_form"
  }, false, true, false, false)
end

local function default_form_phases()
  for kind, expected in pairs({
    finance = "before-layout", inspection = "before-layout",
    ["connection-analysis"] = "after-layout", notification = "after-layout", composer = "after-layout",
    memory = "after-layout-running", registered = "after-remote", [""] = "",
  }) do
    assert(host.local_form_phase(kind, "", "") == expected, kind)
  end
  return nil
end

return {
  cases = cases,
  finance = finance,
  inspection = inspection,
  memory = memory,
  paused_game_forms = paused_game_forms,
  paused_readers_and_composer = paused_readers_and_composer,
  registered_form = registered_form,
  default_form_phases = default_form_phases,
}
