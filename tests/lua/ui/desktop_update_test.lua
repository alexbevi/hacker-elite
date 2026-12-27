-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-update"
  host.test("running_compact", target, "")
  host.test("paused_expanded", target, "")
  host.test("gateway_layout", target, "")
  return nil
end

local function check(phases, running, expanded, layout, remote_first)
  for _, phase in ipairs(phases) do
    host.expect_call(phase)
  end
  assert(host.presentation_tick(running, expanded, layout, remote_first) == "updated")
  return nil
end

local function running_compact()
  return check({
    "hud", "compact_map", "launcher", "finance", "inspection", "notification_pane",
    "composer", "memory", "links", "public_form", "remote", "lan", "bank_account"
  }, true, false, false, true)
end

local function paused_expanded()
  return check({
    "hud", "expanded_map", "launcher", "inspection", "notification_pane", "composer",
    "public_form", "lan", "remote"
  }, false, true, false, false)
end

local function gateway_layout()
  return check({
    "hud", "launcher", "finance", "inspection", "notification_pane", "composer",
    "memory", "links", "public_form", "lan", "remote", "bank_account"
  }, true, false, true, false)
end

return {
  cases = cases,
  running_compact = running_compact,
  paused_expanded = paused_expanded,
  gateway_layout = gateway_layout,
}
