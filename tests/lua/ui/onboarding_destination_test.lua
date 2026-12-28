-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("selected_and_connected_checkpoints", "hacker-elite:onboarding-destination", "")
  return nil
end

local function selected_and_connected_checkpoints()
  assert(host.onboarding_route("published", "selected") == "explanation")
  assert(host.onboarding_route("retry", "selected") == "explanation")
  assert(host.onboarding_route("resume", "selected") == "explanation")
  assert(host.onboarding_route("resume", "connected") == "session")
  assert(host.onboarding_connection_route("resume", "connected", "complete") == "session")
  assert(host.onboarding_connection_route("resume", "connected", "retry") == "session")
  return nil
end

return {cases = cases, selected_and_connected_checkpoints = selected_and_connected_checkpoints}
