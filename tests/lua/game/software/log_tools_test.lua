-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("log_tool_admission", "hacker-elite:software.log-tools", "")
  return nil
end

local function log_tool_admission()
  for title, capability in pairs({
    Log_Deleter = "log-deleter",
    Log_UnDeleter = "log-undeleter",
    Log_Modifier = "log-modifier",
  }) do
    assert(host.select(title, 1.0) == capability)
    assert(host.select(title, 2.5) == capability)
  end
  assert(host.select("log_deleter", 1.0) == "legacy")
  assert(host.select("File_Deleter", 1.0) == "legacy")
  return nil
end

return {cases = cases, log_tool_admission = log_tool_admission}
