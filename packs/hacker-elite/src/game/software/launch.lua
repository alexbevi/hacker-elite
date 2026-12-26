-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  IP_Lookup = "ip-lookup",
  IP_Probe = "ip-probe",
  Trace_Tracker = "trace-tracker",
  File_Copier = "file-copier",
  Voice_Analyser = "voice-analyser",
  File_Deleter = "file-deleter",
  Defrag = "defrag",
  Uplink_Agent_List = "agent-directory",
  Revelation_Tracker = "revelation-tracker",
}
local last_version = {IP_Probe = 3, Trace_Tracker = 4}

local function select(title, version)
  local maximum = last_version[title]
  if maximum and (version < 1 or version > maximum or version % 1 ~= 0) then
    return "unavailable"
  end
  return capabilities[title] or "legacy"
end

return {select = select}
