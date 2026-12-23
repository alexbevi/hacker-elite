-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:remote.internal.versions."

local function open()
  return "briefing"
end

local function handle(state, action)
  if action ~= "return" and action ~= "back" then return "" end
  host.command("close", "")
  return state
end

local function compose(state, address, initial, count)
  for index = 1, count do
    local y = 80 + 30 * (count - index)
    local value = ui .. "unknown"
    if host.decimal_arg("version", index, "version") then
      value = host.format(ui .. "value")
    end
    host.text("label-" .. index, host.cell(index, "label"), "subtitle", 80, y, 155, 25, "", "")
    host.text("value-" .. index, value, "subtitle", 250, y, 160, 25, "", "")
  end
  host.text("back", ui .. "close", "button", 90, 240, 100, 25, "back", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
