-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("selected_and_connected_checkpoints", "hacker-elite:onboarding-destination", "")
  return nil
end

local function selected_and_connected_checkpoints()
  assert(host.decision_two_strings("published", "selected") == "explanation:gateway.selected")
  assert(host.decision_two_strings("retry", "selected") == "explanation:gateway.selected")
  assert(host.decision_two_strings("resume", "selected") == "explanation:gateway.selected")
  assert(host.decision_two_strings("resume", "connected") == "session")
  assert(host.onboarding_connection_route("resume", "connected", "complete") == "session")
  assert(host.onboarding_connection_route("resume", "connected", "retry") == "session")
  return nil
end

return {cases = cases, selected_and_connected_checkpoints = selected_and_connected_checkpoints}
