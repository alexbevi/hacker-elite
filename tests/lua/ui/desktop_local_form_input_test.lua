-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("delivery", "hacker-elite:desktop-local-form-input", "")
  host.test("recovery", "hacker-elite:desktop-local-form-input-recovery", "")
  return nil
end

local function delivery()
  local route = host.desktop_local_form_route
  for _, observer in ipairs({
    {"notification", "pane.mail", "", "notification-pane"},
    {"registered", "custom:files", "gateway-files", "memory-pane"},
  }) do
    local form, operation, snapshot, slot = table.unpack(observer)
    assert(route(form, false, false, false, operation, snapshot) == slot)
    assert(route(form, false, true, false, operation, snapshot) == "")
    assert(route(form, false, true, true, operation, snapshot) == slot)
  end
  for _, modal in ipairs({false, true}) do
    assert(route("registered", true, modal, false, "custom:compose", "mail-draft") == "composer-enter")
    assert(route("registered", false, modal, false, "custom:compose", "mail-draft") == "composer-edit")
  end
  assert(route("registered", false, false, false, "custom:summary", "") == "")
  assert(route("finance", false, false, false, "hacker-elite:finance", "player-accounts") == "")
  return nil
end

local function recovery()
  local route = host.desktop_local_form_route
  assert(route("notification", false, true, false, "pane.mail", "") == "notification-pane")
  assert(route("memory", false, true, false, "custom:files", "gateway-files") == "memory-pane")
  assert(route("composer", true, true, false, "custom:compose", "mail-draft") == "composer-enter")
  assert(route("registered", false, false, false, "custom:summary", "") == "")
  return nil
end

return {cases = cases, delivery = delivery, recovery = recovery}
