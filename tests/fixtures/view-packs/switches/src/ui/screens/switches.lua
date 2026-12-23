-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:remote.security."

local function open()
  return "switches"
end

local function handle(state, action)
  if action == "switch" then
    host.command("toggle", "2")
  elseif action == "missing" then
    host.command("toggle", "4")
  elseif action == "files" then
    host.command("select", "files.list")
  elseif action == "return" then
    host.command("close", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, editable, outcome)
  assert(site == "internal" and count == 3 and editable)
  if initial then
    host.button_field("switch", 140, 180, 120, 25, "switch", "")
    host.text("missing", ui .. "none", "button", 140, 220, 260, 25, "missing", "")
    host.text("files", ui .. "subtitle", "button", 140, 260, 160, 25, "files", "")
  end
  if outcome == "denied" then
    host.alert(ui .. "subtitle", ui .. "toggle.denied")
  else
    local enabled = host.number(2, "enabled") == 1
    host.caption("switch", ui .. (enabled and "enabled" or "disabled"), "", 0)
    if outcome == "changed" and not enabled then error("Rejected status update") end
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
