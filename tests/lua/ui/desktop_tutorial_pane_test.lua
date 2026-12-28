-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("classify", "hacker-elite:desktop-tutorial-pane", "")
  return nil
end

local function classify()
  local pane = host.desktop_tutorial_pane
  for snapshot, role in pairs({
    ["gateway-hardware"] = "hardware",
    ["gateway-layout"] = "hardware",
    ["gateway-files"] = "memory",
    ["agent-status"] = "status",
    ["player-accounts"] = "finance",
    ["mail-draft"] = "composer",
    ["connection-systems"] = "none",
  }) do
    assert(pane("custom:form", snapshot, "") == role, snapshot)
  end
  assert(pane("custom:reader", "", "message") == "mail")
  assert(pane("custom:reader", "", "mission") == "mission")
  assert(pane("custom:form", "", "") == "none")
  return nil
end

return {cases = cases, classify = classify}
