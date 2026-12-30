-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("scan", "hacker-elite:tasks.lan-discovery-admission", "")
  host.test("targeted_tools", "hacker-elite:tasks.lan-discovery-admission", "")
  return nil
end

local function scan()
  local function choose(phase, go, connected, completed)
    return host.choose("scan", phase, go, connected, false, completed, 10)
  end
  assert(choose("finished", true, false, 300) == "start-scan")
  assert(choose("scanning", false, false, 0) == "advance")
  assert(choose("scanning", false, false, 1) == "retire")
  assert(choose("scanning", false, true, 1) == "advance")
  assert(choose("finished", false, false, 300) == "hold")
  assert(choose("idle", false, false, 0) == "hold")
  return nil
end

local function targeted_tools()
  local choose = host.choose
  for _, tool in ipairs({"probe", "spoof", "force"}) do
    assert(choose(tool, "targeted", false, false, true, 0, 10) == "start-target")
    assert(choose(tool, "scanning", false, false, true, 0, 10) == "retire")
    assert(choose(tool, "scanning", false, true, true, 0, 10) == "advance")
  end
  assert(choose("probe", "links", false, false, true, 1, 10) == "retire")
  assert(choose("probe", "finished", false, false, true, 100, 10) == "clear-target")
  assert(choose("force", "finished", false, true, true, 100, 10) == "clear-target")
  assert(choose("spoof", "failed", false, true, true, 100, 10) == "hold")
  assert(choose("spoof", "failed", false, false, true, 100, 10) == "retire")
  return nil
end

return { cases = cases, scan = scan, targeted_tools = targeted_tools }
