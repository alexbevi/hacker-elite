-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  IP_Lookup = "ip-lookup",
  File_Copier = "file-copier",
  Voice_Analyser = "voice-analyser",
  File_Deleter = "file-deleter",
  Defrag = "defrag",
  Uplink_Agent_List = "agent-directory",
  Revelation_Tracker = "revelation-tracker",
}
local probe_versions = {[1] = true, [2] = true, [3] = true}

local function select(title, version)
  if title == "IP_Probe" then
    return probe_versions[version] and "ip-probe" or "unavailable"
  end
  return capabilities[title] or "legacy"
end

return {select = select}
