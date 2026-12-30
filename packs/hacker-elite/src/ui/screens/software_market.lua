-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:software.market.ui."
local pitch = 20
local capacity = (768 - 245) // pitch
local details_y = 50 + pitch * capacity
local failure_sound = "failure.wav"

local function open()
  return "0"
end

local function inspect(index, version)
  host.command("inspect", index .. ":" .. version)
end

local function handle(state, action, running, value, count, selected, version, versions)
  local offset = tonumber(state)
  if action == "escape" or action == "exit" then
    host.command("close", "")
  elseif action == "refresh" then
    return state
  elseif action == "scroll" then
    return tostring(math.max(0, math.min(value, count - capacity)))
  elseif action == "choose" then
    if value < 1 or value > capacity or offset + value > count then return "" end
    inspect(offset + value, 1)
  elseif selected == 0 then
    return ""
  elseif action == "previous" and version > 1 then
    inspect(selected, version - 1)
  elseif action == "next" and version < versions then
    inspect(selected, version + 1)
  elseif action == "purchase" then
    host.command("purchase", "")
  elseif action == "requote" then
    if selected <= offset or selected > offset + capacity then
      return tostring(math.min(selected - 1, math.max(0, count - capacity)))
    end
  else
    return ""
  end
  return state
end

local function header(id, field, x, width, column_x, column_width)
  local key = prefix .. "header." .. field
  local tip = column_x and key .. ".tooltip" or ""
  host.text("swsales_" .. id, key, "clipped-button", x, 30, width, 15, "header", tip)
  if column_x then
    local format = field == "name" and "" or prefix .. field
    host.column(field, column_x, column_width, format, field)
  end
end

local function button(id, action, dy)
  local key = prefix .. action
  local label = key .. ".label"
  local width = host.measured(label) and 124 or 72
  host.text("swsales_" .. id, label, "clipped-button", 588, details_y + dy, width, 15,
    action, key .. ".tooltip")
end

local function layout()
  host.list("SWsale ", 20, 50, 624, pitch, 17, capacity, "choose")
  host.row_tip(prefix .. "row.tooltip")
  header("name", "name", 20, 237, 5, 230)
  header("version", "version", 260, 22, 240, 28)
  header("cost", "cost", 285, 60, 270, 60)
  header("requires", "size", 350, 57, 335, 57)
  header("padding", "padding", 412, 249)

  host.panel("swsales_details", 20, details_y, 565, 110)
  button("accept", "purchase", 0)
  button("nextver", "next", 20)
  button("prevver", "previous", 40)
  button("exit", "exit", 95)
  host.scrollbar("swsales_scroll", 646, 47, pitch * capacity, "scroll",
    prefix .. "scroll.up", prefix .. "scroll.track", prefix .. "scroll.down")
  host.cache(failure_sound)
end

local function row(slot, index, balance)
  local selected = host.selected(index)
  local dimmed = host.number(index, "cost") > balance
  local from = selected and "PanelHighlightB" or ""
  local to = selected and "PanelHighlightA" or ""
  host.record(slot, dimmed, from, to, "PanelBorder", selected)
end

local function feedback(outcome)
  local message = prefix .. "feedback." .. outcome
  host.display(message, host.bytes(message) * 50)
  if outcome ~= "purchased" then
    host.play(failure_sound, 25)
  end
end

local function compose(state, address, initial, count, selected, changed, balance, outcome)
  if initial then layout() end

  local offset = tonumber(state)
  host.range(count, offset)
  for slot = 1, math.min(capacity, count - offset) do
    row(slot, offset + slot, balance)
  end

  if outcome ~= "" then
    feedback(outcome)
  elseif changed then
    host.display(host.cell(0, "description"), 2000)
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }
