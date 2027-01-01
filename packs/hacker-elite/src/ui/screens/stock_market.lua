-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:stock-market."
local id = "stock_market_"
local capacity = 14
local months = {
  "january", "february", "march", "april", "may", "june",
  "july", "august", "september", "october", "november", "december",
}

local function signed(value)
  return ((value + 0x80000000) & 0xffffffff) - 0x80000000
end

local function change(price, previous)
  if previous == 0 then return 0 end
  local percent = math.modf(signed(price - previous) * 100 / previous)
  if percent < -0x80000000 or percent > 0x7fffffff then return -0x80000000 end
  return percent
end

local function quote(index, trading)
  host.string_arg("name", host.company(index))
  local month = host.fact(index, "month")
  if month < 0 then return host.format(key .. "unknown") end
  local price = host.price(index, month)
  host.integer_arg("price", price)
  host.integer_arg("change", change(price, host.price(index, (month - 1) % #months)))
  if trading then host.integer_arg("shares", host.fact(index, "shares")) end
  return host.format(key .. (trading and "owned-quote" or "quote"))
end

local function hide(name)
  host.region(id .. name, 0, 0, 0, 0, "", "")
end

local function button(name, label, x, y, w, h, enabled)
  if not enabled then return hide(name) end
  host.text(id .. name, key .. label, "button", x, y, w, h, name, "")
end

local function list(detail, offset, trading)
  local count = 0
  if not detail then
    count = host.search(1, 3)
    host.region(id .. "filter", 46, 103, 248, 22, "edit", "")
    host.editor("filter", id .. "filter", "boxed")
    host.inputs("", id .. "apply_filter")
    if count == 0 then host.text(id .. "empty", key .. "no-results", "clipped-body", 46, 137, 406, 42, "", "") end
  end
  button("apply_filter", "filter", 315, 103, 136, 22, not detail)
  button("prev", "prev", 46, 429, 92, 22, not detail and offset > 0)
  button("next", "next", 150, 429, 92, 22, offset + capacity < count)
  for slot = 0, capacity - 1 do
    local name = "row " .. slot
    if offset + slot < count then
      host.text(id .. name, quote(offset + slot, trading), "clipped-row", 46, 132 + 20 * slot, 405, 19, tostring(slot), "")
    else
      hide(name)
    end
  end
end

local function axis(price, y)
  host.integer_arg("price", price)
  host.text(id .. "axis " .. y, host.format(key .. "axis-price"), "clipped-body", 46, y - 8, 100, 20, "", "")
end

local function point(x, y)
  host.point(x + 0.0, y + 0.0)
end

local function chart(prices, month)
  local low = math.min(0, table.unpack(prices))
  local high = math.max(150, table.unpack(prices))
  local left, top, width, height = 148, 149, 297, 66
  axis(high, top)
  axis(low, top + height)
  host.path("PanelBorder", 0)
  point(left + width, top)
  point(left, top)
  point(left, top + height)
  point(left + width, top + height)
  host.path("TitleText", 1)
  for i = 0, #prices - 1 do
    local price = prices[(month + 1 + i) % #prices + 1]
    local fraction = (high - price) / (high - low)
    point(left + width * i // (#prices - 1), top + height * fraction)
  end
end

local function history(year, month)
  if month < 0 then
    host.text(id .. "unavailable", key .. "no-history", "clipped-body", 46, 152, 406, 42, "", "")
    return
  end
  local prices = {}
  for i = 1, #months do prices[i] = host.price(0, i - 1) end
  chart(prices, month)
  for i = 0, #months - 1 do
    local index = (month - i) % #months
    host.text_arg("month", "hacker-elite:calendar.month." .. months[index + 1])
    host.integer_arg("year", index > month and year - 1 or year)
    host.integer_arg("price", prices[index + 1])
    host.text(id .. "month " .. (i + 1), host.format(key .. "history"), "clipped-body",
              46 + 196 * (i // 6), 221 + 18 * (i % 6), 188, 18, "", "")
  end
end

local function position(enabled)
  if enabled then
    local shares, paid = host.fact(0, "shares"), host.fact(0, "paid")
    local value = signed(shares * host.fact(0, "price"))
    host.integer_arg("shares", shares)
    host.integer_arg("paid", paid)
    host.integer_arg("value", value)
    host.integer_arg("profit", signed(value - paid))
    host.text(id .. "position", host.format(key .. "position"), "clipped-body", 46, 333, 405, 24, "", "")
  else
    hide("position")
  end
  button("buy", "buy", 46, 373, 140, 23, enabled)
  button("sell", "sell", 198, 373, 140, 23, enabled)
end

local function open()
  return "quotes"
end

local function handle(state, action, detail, offset, count, trading)
  if action == "back" then
    host.command(detail and "list" or "menu", "")
  elseif detail then
    if not trading or (action ~= "buy" and action ~= "sell") then return "" end
    host.command(action, "")
  elseif action == "apply_filter" then
    host.command("filter", "0")
  elseif action == "next" and offset + capacity < count then
    host.command("page", tostring(offset + capacity))
  elseif action == "prev" and offset >= capacity then
    host.command("page", tostring(offset - capacity))
  else
    local slot = math.tointeger(action)
    if not slot or slot < 0 or slot >= capacity or offset + slot >= count then return "" end
    host.command("inspect", tostring(offset + slot))
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, detail, offset, trading, year, month)
  host.use_measured()
  host.text(id .. "title", key .. "title", "title", 46, 67, 406, 26, "", "")
  list(detail, offset, trading)
  if detail then
    host.string_arg("name", host.company(0))
    host.text(id .. "detail", host.format(key .. "detail"), "subtitle", 46, 111, 406, 26, "", "")
    history(year, month)
  end
  position(detail and trading and host.fact(0, "month") >= 0)
  button("back", "back", 358, 429, 93, 22, true)
  return "form"
end

return { open = open, handle = handle, compose = compose }
