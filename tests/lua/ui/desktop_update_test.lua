-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-update"
  host.test("finance", target, "")
  host.test("inspection", target, "")
  host.test("memory", target, "")
  host.test("paused_game_forms", target, "")
  host.test("paused_readers_and_composer", target, "")
  host.test("registered_form", target, "")
  return nil
end

local function check(form, phases, running, expanded, layout, remote_first)
  host.stub_text("active_local_form", form)
  for _, phase in ipairs(phases) do
    host.expect_call(phase)
  end
  assert(host.presentation_tick(running, expanded, layout, remote_first) == "updated")
  return nil
end

local function finance()
  return check("finance", {
    "hud", "compact_map", "launcher", "update_local_form", "gateway_layout",
    "links", "public_form", "remote", "lan", "bank_account"
  }, true, false, false, true)
end

local function inspection()
  return check("inspection", {
    "hud", "launcher", "update_local_form", "gateway_layout", "public_form", "lan", "remote", "bank_account"
  }, false, false, true, false)
end

local function memory()
  return check("memory", {
    "hud", "launcher", "gateway_layout", "update_local_form",
    "links", "public_form", "lan", "remote", "bank_account"
  }, true, false, true, false)
end

local function paused_game_forms()
  check("finance", {
    "hud", "expanded_map", "launcher", "update_local_form", "gateway_layout", "public_form", "lan", "remote", "bank_account"
  }, false, true, false, false)
  for _, form in ipairs({ "", "memory" }) do
    check(form, {
      "hud", "expanded_map", "launcher", "gateway_layout", "public_form", "lan", "remote", "bank_account"
    }, false, true, false, false)
  end
  return nil
end

local function paused_readers_and_composer()
  for _, form in ipairs({ "connection-analysis", "notification", "composer" }) do
    check(form, {
      "hud", "expanded_map", "launcher", "gateway_layout", "update_local_form",
      "public_form", "lan", "remote", "bank_account"
    }, false, true, false, false)
  end
  return nil
end

local function registered_form()
  check("registered", {
    "hud", "compact_map", "launcher", "gateway_layout", "links", "public_form",
    "remote", "lan", "bank_account", "update_local_form"
  }, true, false, false, true)
  return check("registered", {
    "hud", "expanded_map", "launcher", "gateway_layout", "public_form",
    "lan", "remote", "bank_account", "update_local_form"
  }, false, true, false, false)
end

return {
  cases = cases,
  finance = finance,
  inspection = inspection,
  memory = memory,
  paused_game_forms = paused_game_forms,
  paused_readers_and_composer = paused_readers_and_composer,
  registered_form = registered_form,
}
