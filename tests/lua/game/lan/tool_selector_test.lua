-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("scan", "hacker-elite:tasks.lan-tool-selector", "")
  host.test("node_tools", "hacker-elite:tasks.lan-tool-selector", "")
  return nil
end

local function scan()
  host.expect_three_strings("bind", "tasks.lan-scan", "tasks.lan-scan-flow", "tasks.lan-discovery-admission")
  assert(host.select("scan", 1.0) == nil)
  return nil
end

local function node_tools()
  local providers = {
    {"probe", "tasks.lan-probe", "tasks.lan-probe-flow"},
    {"spoof", "tasks.lan-spoof", "tasks.lan-spoof-flow"},
    {"force", "tasks.lan-force", "tasks.lan-force-flow"},
  }
  for _, row in ipairs(providers) do
    host.expect_four_strings("bind", row[2], row[3], "tasks.lan-discovery-admission", "tasks.lan-target-admission")
    assert(host.select(row[1], 1.0) == nil)
  end
  return nil
end

return { cases = cases, scan = scan, node_tools = node_tools }
