-- SPDX-License-Identifier: GPL-3.0-or-later

local layouts = {
  ["trace-tracker"] = "hacker-elite:trace-tracker-window",
  ["voice-analyser"] = "hacker-elite:voice-analyser-window",
  ["ip-lookup"] = "hacker-elite:ip-lookup-window",
  ["file-copier"] = "hacker-elite:file-copier-window",
  ["file-deleter"] = "hacker-elite:file-deleter-window",
  defrag = "hacker-elite:defrag-window",
  ["agent-directory"] = "hacker-elite:agent-directory-window",
  ["revelation-tracker"] = "hacker-elite:revelation-tracker-window",
}

local raise_on_reopen = {
  ["voice-analyser"] = true,
  ["ip-lookup"] = true,
  ["agent-directory"] = true,
  ["revelation-tracker"] = true,
  ["gateway.device"] = true,
  ["security-bypass"] = true,
}

local function handle(capability, phase, visible)
  if phase == "focus" or phase == "close" then
    if visible then
      host.command(phase == "focus" and "select" or "close", "")
    end
  elseif phase == "launch" or phase == "reopen" then
    if not visible then
      host.command("show", layouts[capability] or "")
    elseif phase == "reopen" and raise_on_reopen[capability] then
      host.command("raise", "")
    end
  end
  return capability
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
