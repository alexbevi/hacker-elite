-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:remote.internal.rankings."

local function open()
  return "podium"
end

local function handle(state, action)
  if action ~= "back" and action ~= "return" then return "" end
  host.command("close", "")
  return state
end

local function compose(state, address, initial, count, outside)
  host.text("first", host.cell(1, "handle"), "clipped-text", 90, 116, 180, 22, "", "")
  host.integer_arg("rank", host.number(outside and 0 or 1, "rank"))
  host.text("standing", host.format(ui .. "rank-value"), "clipped-text", 280, 116, 80, 22, "", "")
  host.text("back", ui .. "exit", "button", 90, 150, 120, 24, "back", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
