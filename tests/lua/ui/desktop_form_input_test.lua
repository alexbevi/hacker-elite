-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("delivery", "hacker-elite:desktop-form-input", "")
  host.test("recovery", "hacker-elite:desktop-form-input-recovery", "")
  return nil
end

local function delivery()
  local route = host.desktop_form_route
  assert(route("public-editor", false, false, false) == "form")
  assert(route("public-editor", true, true, false) == "form")
  assert(route("public-editor", true, false, false) == "ignore")
  assert(route("public-editor", true, false, true) == "controls")
  for _, owner in ipairs({"links", "computer", "quotes", "bank-account", "registration"}) do
    assert(route(owner, true, false, true) == "form")
  end
  return nil
end

return {cases = cases, delivery = delivery, recovery = delivery}
