-- SPDX-License-Identifier: GPL-3.0-or-later
local market = "hacker-elite:hardware.market."
local ui = market .. "ui."
local prefix = "hardware_market_"
local capacity, pitch = 12, 20
local details_y = 50 + capacity * pitch
local categories = {
  { name = "cpu", x = 80, y = 180 },
  { name = "memory", x = 280, y = 180 },
  { name = "modem", x = 80, y = 230 },
  { name = "security", x = 280, y = 230 }
}
local feedback = {
  ordered = "ordered",
  credits = "credits",
  capacity = "capacity",
  denied = "denied",
  ["security-slot"] = "security.slot",
  ["driver-space"] = "security.driver-space"
}

local function open()
  return "0"
end

local function selection(state, count)
  local position = tonumber(state)
  return position // (count + 1), position % (count + 1)
end

local function position(offset, index, count)
  return tostring(offset * (count + 1) + index)
end

local function handle(state, action, running, slot, count, _, category)
  local offset, selected = selection(state, count)
  if action == "escape" or action == "back" then
    host.command(category == "" and "close" or "browse", "")
  elseif category == "" then
    for _, option in ipairs(categories) do
      if action == option.name then
        host.command("browse", option.name)
        return state
      end
    end
    return ""
  elseif action == "refresh" then
    return state
  elseif action == "up" or action == "down" then
    local step = action == "up" and -1 or 1
    return position(math.max(0, math.min(offset + step, count - capacity)), selected, count)
  elseif action == "choose" then
    local index = offset + slot
    if slot < 1 or slot > capacity or index > count then return "" end
    host.command("inspect", tostring(index))
    return position(offset, index, count)
  elseif action == "order" and selected > 0 then
    host.command("purchase", tostring(selected))
  else
    return ""
  end
  return state
end

local function option(id, label, asset, action, x, y)
  local image = "upgrades/" .. asset
  local key = ui .. label
  host.text(id .. "_caption", key, "clipped-title", x + 42, y, 146, 24, "", "")
  host.icon(id, image .. ".tif", image .. "_h.tif", image .. "_c.tif",
    x, y, 32, 32, action, key .. ".tooltip")
end

local function selector()
  for _, entry in ipairs(categories) do
    local name = entry.name
    option(prefix .. "category_" .. name, name, name, name, entry.x, entry.y)
  end
  option(prefix .. "menu", "menu", "exit", "back", 280, 320)
end

local function button(action, name, y)
  local key = ui .. name
  host.text(prefix .. action, key, "button", 360, y, 88, 18, action, key .. ".tooltip")
end

local function layout(category, count)
  host.text(prefix .. "name", ui .. "name", "button", 20, 30, 330, 15, "", "")
  host.text(prefix .. "cost", ui .. "cost", "button", 354, 30, 72, 15, "", "")
  host.keyed_list(20, 50, 406, pitch, 17, capacity, "choose")
  host.row_tip(ui .. "details.tooltip")
  host.column("amount", 0, 330, market .. category, "amount")
  host.column("price", 329, 77, ui .. "price", "price")
  host.shape(prefix .. "scroll_up", "up", 430, 50, 18, 16, "up", ui .. "scroll.up")
  host.shape(prefix .. "track", "panel", 430, 68, 18, details_y - 91, "", "")
  host.shape(prefix .. "scroll_down", "down", 430, details_y - 21, 18, 16, "down", ui .. "scroll.down")
  host.panel(prefix .. "details", 20, details_y, 330, 110)
  if count > 0 then button("order", "order", details_y) end
  button("back", "categories", details_y + 92)
end

local function description(category, amount)
  host.integer_arg("amount", amount)
  local item = host.format(market .. category)
  host.text_arg("item", item)
  if category == "memory" then
    host.integer_arg("amount", amount)
  else
    host.string_arg("model", tostring(amount))
  end
  return host.format(ui .. "details." .. category)
end

local function compose(state, address, initial, count, selected, changed, category, amount, balance, outcome)
  if category == "" then
    selector()
    return "selector"
  end
  if initial then layout(category, count) end
  local offset = selection(state, count)
  host.range(count, offset)
  for slot = 1, math.min(capacity, count - offset) do
    local index = offset + slot
    local dim = host.number(index, "price") > balance
    host.record(slot, dim, "", "", "PanelBorder", host.selected(index))
    host.row_id(prefix .. category .. "_" .. host.number(index, "amount"))
  end

  if outcome ~= "" then
    host.display(ui .. feedback[outcome], 0)
  elseif changed then
    host.display(description(category, amount), 2000)
  elseif initial and count == 0 then
    host.display(ui .. "empty", 0)
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }
