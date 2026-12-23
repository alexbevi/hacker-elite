-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:remote.internal.rankings."
local status = {[0] = "active", [1] = "in-jail", [2] = "deceased"}
local columns = {
  {name = "rank", x = 90, width = 84},
  {name = "agent", x = 184, width = 280},
  {name = "status", x = 476, width = 109},
}

local function open()
  return "standings"
end

local function handle(state, action)
  if action ~= "exit" and action ~= "escape" then return "" end
  host.command("close", "")
  return state
end

local function line(suffix, y, style, values)
  for i, column in ipairs(columns) do
    local id = "rankings-" .. column.name .. "-" .. suffix
    local text = values and values[i] or ui .. column.name
    host.text(id, text, style, column.x, y, column.width, 22, "", "")
  end
end

local function row(index, y)
  local outside = index == 0
  local player = outside or host.selected(index)
  if player and not outside then
    host.shape("rankings-highlight", "highlight", 90, y, 495, 22, "", "")
  end
  host.integer_arg("rank", host.number(index, "rank"))
  local rank = host.format(ui .. "rank-value")
  host.text_arg("handle", host.cell(index, "handle"))
  local agent = host.format(ui .. (player and "player-value" or "agent-value"))
  local state = outside and "active" or status[host.number(index, "status")] or "unknown"
  line(outside and "player" or tostring(index), y, "clipped-text", {rank, agent, ui .. state})
end

local function compose(state, address, initial, count, outside)
  host.text("rankings-heading", ui .. "title", "title", 90, 74, 495, 30, "", "")
  line("heading", 116, "subtitle")
  local y = 140
  for i = 1, count do
    row(i, y)
    y = y + 22
  end
  if outside then
    host.text("rankings-player-heading", ui .. "your-standing", "subtitle", 90, y + 8, 495, 22, "", "")
    row(0, y + 30)
    y = y + 52
  end
  host.text("rankings-close", ui .. "exit", "button", 465, y + 18, 120, 24, "exit", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
