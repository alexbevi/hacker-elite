-- SPDX-License-Identifier: GPL-3.0-or-later

local file_tools = (...).file_tool_registration

local layouts = {
  ["trace-tracker"] = "hacker-elite:trace-tracker-window",
  ["security-bypass"] = "hacker-elite:security-bypass-window",
  ["progress-tool"] = "hacker-elite:progress-tool-window",
  decypher = "hacker-elite:decypher-window",
  tutorial = "hacker-elite:tutorial-window",
  ["password-breaker"] = "hacker-elite:password-panel",
  ["voice-analyser"] = "hacker-elite:voice-analyser-window",
  ["ip-lookup"] = "hacker-elite:ip-lookup-window",
  ["agent-directory"] = "hacker-elite:agent-directory-window",
  ["revelation-tracker"] = "hacker-elite:revelation-tracker-window",
  ["motion-sensor"] = "hacker-elite:motion-sensor-window",
  ["self-destruct"] = "hacker-elite:gateway-confirmation-window",
}

local function resolve(kind)
  return file_tools.layout_for(kind) or layouts[kind] or ""
end

return { resolve = resolve }
