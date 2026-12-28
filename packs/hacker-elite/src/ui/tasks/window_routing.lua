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
}

local device_layouts = {
  ["motion-sensor"] = "hacker-elite:motion-sensor-window",
  ["self-destruct"] = "hacker-elite:gateway-confirmation-window",
}

local raise_on_reopen = {
  ["voice-analyser"] = true,
  ["ip-lookup"] = true,
  ["agent-directory"] = true,
  ["revelation-tracker"] = true,
  ["gateway.device"] = true,
  ["security-bypass"] = true,
}

local focus = {["security-bypass"] = "select-and-raise"}

local raise_when_selected = {
  tutorial = true,
  ["revelation-tracker"] = true,
  ["file-copier"] = true,
  ["file-deleter"] = true,
  defrag = true,
  decrypter = true,
  ["log-deleter"] = true,
  ["log-undeleter"] = true,
  ["log-modifier"] = true,
}

local function handle(capability, phase, visible, following, running, device_kind)
  if host.attaching and host.attaching() then phase = "attach" end
  if phase == "focus" and visible then
    host.command(focus[capability] or "select", "")
  elseif phase == "close" and visible then
    host.command("close", "")
  elseif phase == "foreground" and visible then
    if raise_when_selected[capability] or (capability == "voice-analyser" and following and running) then
      host.command("raise", "")
    end
  elseif phase == "launch" or phase == "reopen" or phase == "attach" then
    if not visible then
      local target = layouts[capability]
      if capability == "gateway.device" then
        target = device_layouts[device_kind]
      end
      host.command("show", target or "")
    elseif phase ~= "launch" and raise_on_reopen[capability] then
      host.command("raise", "")
    end
  end
  return capability
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
