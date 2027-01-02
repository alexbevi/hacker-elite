-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("requests", "hacker-elite:public-onboarding", "")
  host.test("deferred_gateway", "hacker-elite:public-onboarding", "")
  return nil
end

local function requests()
  local routes = {
    page = "open-page", login = "login", register = "stage-registration",
    connect = "connect", ["retry-explanation"] = "explain", ["cancel-explanation"] = "login"
  }
  for event, operation in pairs(routes) do
    assert(host.onboarding_transition(event, false, false, false) == operation)
  end
  return nil
end

local function deferred_gateway()
  assert(host.onboarding_transition("draft-ready", true, false, false) == "select-gateway:gateway.select")
  assert(host.onboarding_transition("draft-ready", true, true, false) == "stay")
  assert(host.onboarding_transition("draft-ready", false, false, false) == "stay")
  assert(host.onboarding_transition("gateway-choice", false, false, false) == "publish-gateway")
  assert(host.onboarding_transition("gateway-choice", false, false, true) == "stay")
  return nil
end

return { cases = cases, requests = requests, deferred_gateway = deferred_gateway }
