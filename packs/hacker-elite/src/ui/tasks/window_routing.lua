-- SPDX-License-Identifier: GPL-3.0-or-later

local file_tools = (...).file_tool_registration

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
}

local function handle(capability, phase, visible, following, running, device_kind)
  if host.attaching and host.attaching() then phase = "attach" end
  if phase == "focus" and visible then
    host.command(focus[capability] or "select", "")
  elseif phase == "close" and visible then
    host.command("close", "")
  elseif phase == "foreground" and visible then
    if host.window_in_front and host.window_in_front() then return capability end
    if raise_when_selected[capability] or file_tools.layout_for(capability)
      or (capability == "voice-analyser" and following and running) then
      host.command("raise", "")
    end
  elseif phase == "launch" or phase == "reopen" or phase == "attach" then
    if not visible then
      local target = host.registered_view()
      if target ~= "" then host.command("show", target) end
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
