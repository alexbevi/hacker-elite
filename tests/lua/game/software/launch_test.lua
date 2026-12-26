-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:software.launch"
  host.test("ip_addressing", target, "")
  host.test("file_utilities", target, "")
  host.test("desktop_tools", target, "")
  host.test("trace_tracker_versions", target, "")
  return nil
end

local function ip_addressing()
  assert(host.select("IP_Lookup", 1.0) == "ip-lookup")
  assert(host.select("IP_Lookup", 2.5) == "ip-lookup")
  for _, version in ipairs({1.0, 2.0, 3.0}) do
    assert(host.select("IP_Probe", version) == "ip-probe")
  end
  for _, version in ipairs({0.5, 1.5, 3.5, 4.0}) do
    assert(host.select("IP_Probe", version) == "unavailable")
  end
  assert(host.select("ip_probe", 1.0) == "legacy")
  assert(host.select("Unrecognized", 1.0) == "legacy")
  return nil
end

local function file_utilities()
  assert(host.select("File_Copier", 1.0) == "file-copier")
  assert(host.select("File_Deleter", 2.5) == "file-deleter")
  assert(host.select("Defrag", 1.0) == "defrag")
  assert(host.select("Voice_Analyser", 2.0) == "voice-analyser")
  assert(host.select("file_copier", 1.0) == "legacy")
  return nil
end

local function desktop_tools()
  assert(host.select("Uplink_Agent_List", 1.0) == "agent-directory")
  assert(host.select("Revelation_Tracker", 1.0) == "revelation-tracker")
  assert(host.select("Revelation", 1.0) == "legacy")
  return nil
end

local function trace_tracker_versions()
  for _, version in ipairs({1.0, 2.0, 3.0, 4.0}) do
    assert(host.select("Trace_Tracker", version) == "trace-tracker")
  end
  for _, version in ipairs({0.5, 2.5, 4.5, 5.0}) do
    assert(host.select("Trace_Tracker", version) == "unavailable")
  end
  return nil
end

return {cases = cases, ip_addressing = ip_addressing, file_utilities = file_utilities, desktop_tools = desktop_tools, trace_tracker_versions = trace_tracker_versions}
