-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:mission.board.ui."
local slots, window = 26, 12

local function open()
  return "0"
end

local function handle(state, action, running, value, count, selected)
  local offset = tonumber(state)
  if action == "exit" or (action == "escape" and running) then
    host.command("close", "")
  elseif action == "escape" then
    return state
  elseif action == "scroll" or action == "refresh" then
    local requested = action == "scroll" and value or offset
    return tostring(math.max(0, math.min(requested, count - window)))
  elseif action == "select" and value >= 1 and value <= slots and offset + value <= count then
    host.command("inspect", tostring(offset + value))
  elseif selected and (action == "accept" or action == "contact") then
    host.command(action, "")
  else
    return ""
  end
  return state
end

local function button(name, x, y, width)
  local key = ui .. name
  width = width or (host.measured(key .. ".label") and 124 or 70)
  host.text("bbs_" .. name, key .. ".label", "clipped-button", x, y, width, 15,
    name, key .. ".tooltip")
end

local function layout()
  button("date", 20, 30, 100)
  button("subject", 125, 30, 532)
  button("accept", 588, 570)
  button("contact", 588, 590)
  button("exit", 588, 665)
  host.list("BBmessage ", 20, 50, 620, 20, 17, slots, "select")
  host.fixed_window(window)
  host.row_tip(ui .. "row.tooltip")
  host.scrollbar("bbs_scroll", 642, 47, 520, "scroll",
    ui .. "scroll.up", ui .. "scroll.track", ui .. "scroll.down")
  host.panel("bbs_details", 20, 570, 565, 110)
end

local function row(slot, index, rank)
  local minimum = host.number(index, "minimum")
  local date, subject, shade = ui .. "unknown", ui .. "encrypted", 51
  if minimum >= 0 then
    date = host.date(host.number(index, "date"), "hacker-elite:calendar.short")
    subject = host.cell(index, "subject")
    shade = math.max(5, math.min(10, 10 - rank + minimum)) * 255 // 10
  end
  local top, bottom = "", ""
  if host.selected(index) then
    top, bottom = "PanelHighlightB", "PanelHighlightA"
  end
  host.pair(slot, shade, top, bottom, "PanelHighlightBorder", date, 5, subject, 110)
end

local function details(selected, changed, operation, outcome)
  if outcome == "unsupported" then
    host.alert(ui .. "unsupported.title", ui .. "unsupported.body")
  elseif not selected then
    host.display(ui .. "blank", 0)
  elseif changed then
    local body = host.cell(0, "details")
    host.display(body == "" and ui .. "denied" or body, 2000)
  elseif outcome ~= "" then
    if operation == "contact" and outcome ~= "insufficient-rating" then outcome = "denied" end
    local message = ui .. operation .. "." .. outcome
    host.display(message, host.bytes(message) * 50)
  end
end

local function compose(state, address, initial, count, selected, changed, rank, operation, outcome)
  if initial then layout() end
  local offset = tonumber(state)
  host.range(count, offset)
  for slot = 1, math.min(slots, count - offset) do
    row(slot, offset + slot, rank)
  end
  details(selected, changed, operation, outcome)
  return "list"
end

return { open = open, handle = handle, compose = compose }
