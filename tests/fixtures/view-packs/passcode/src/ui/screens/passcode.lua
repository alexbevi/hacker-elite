-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "passcode"
end

local function handle(state, action)
  if action == "aim" then
    host.command("target", "")
  elseif action == "remember" then
    host.command("prefill", "")
  elseif action == "skip" then
    host.command("submit", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name)
  assert(initial and site == "internic" and count == 1)
  host.region("passcode_entry", 180, 234, 160, 18, "aim", "")
  host.input("passcode_entry", 15)
  host.text("passcode_recall", host.cell(1, "value"), "clipped-text", 180, 300, 250, 16, "remember", "")
  host.region("passcode_skip", 180, 335, 50, 16, "skip", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
