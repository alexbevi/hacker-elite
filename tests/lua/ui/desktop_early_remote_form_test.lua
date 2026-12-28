-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("eligibility", "hacker-elite:desktop-early-remote-form", "")
  return nil
end

local function eligibility()
  local route = host.desktop_early_form_route
  for _, kind in ipairs({"gateway-form", "public-menu", "routed-service"}) do
    assert(route(kind, false, false) == "form", kind)
    assert(route(kind, true, false) == "form", kind)
  end
  assert(route("computer", false, true) == "controls")
  assert(route("computer", true, false) == "form")
  for _, kind in ipairs({"service-welcome", "service-topic"}) do
    assert(route(kind, false, true) == "controls", kind)
    assert(route(kind, true, false) == "ignore", kind)
    assert(route(kind, true, true) == "form", kind)
  end
  assert(route("service-page", true, true) == "controls")
  return nil
end

return {cases = cases, eligibility = eligibility}
