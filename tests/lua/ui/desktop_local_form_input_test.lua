-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("delivery", "hacker-elite:desktop-local-form-input", "")
  return nil
end

local function delivery()
  local route = host.desktop_form_route
  for form, slot in pairs({notification = "notification-pane", memory = "memory-pane"}) do
    assert(route(form, false, false, false) == slot)
    assert(route(form, false, true, false) == "")
    assert(route(form, false, true, true) == slot)
  end
  for _, modal in ipairs({false, true}) do
    assert(route("composer", true, modal, false) == "composer-enter")
    assert(route("composer", false, modal, false) == "composer-edit")
  end
  for _, form in ipairs({"finance", "inspection", "connection-analysis", "registered"}) do
    assert(route(form, false, false, false) == "")
  end
  return nil
end

return {cases = cases, delivery = delivery}
