-- SPDX-License-Identifier: GPL-3.0-or-later

local layouts = {
  ["trace-tracker"] = "hacker-elite:trace-tracker-window",
  ["security-bypass"] = "hacker-elite:security-bypass-window",
  ["progress-tool"] = "hacker-elite:progress-tool-window",
  decypher = "hacker-elite:decypher-window",
  decrypter = "hacker-elite:decrypter-window",
  ["log-modifier"] = "hacker-elite:log-modifier-window",
  ["log-deleter"] = "hacker-elite:log-deleter-window",
  ["log-undeleter"] = "hacker-elite:log-undeleter-window",
  tutorial = "hacker-elite:tutorial-window",
  ["password-breaker"] = "hacker-elite:password-panel",
  ["voice-analyser"] = "hacker-elite:voice-analyser-window",
  ["ip-lookup"] = "hacker-elite:ip-lookup-window",
  ["file-copier"] = "hacker-elite:file-copier-window",
  ["file-deleter"] = "hacker-elite:file-deleter-window",
  defrag = "hacker-elite:defrag-window",
  ["agent-directory"] = "hacker-elite:agent-directory-window",
  ["revelation-tracker"] = "hacker-elite:revelation-tracker-window",
  ["motion-sensor"] = "hacker-elite:motion-sensor-window",
  ["self-destruct"] = "hacker-elite:gateway-confirmation-window",
}

local function resolve(presenter)
  return layouts[presenter] or ""
end

return { resolve = resolve }
