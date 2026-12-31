-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:gateway.catalogue.ui."
local id = "changegateway_"
local capacity = 10
local price = ui .. "price"
local accessing = ui .. "accessing"

local function open()
  return "initial"
end

local function handle(state, action, running, value, count, selected, offset, quote, balance, mode, pending)
  if action == "close" or (action == "escape" and running) then
    host.command("close", "")
  elseif mode ~= "" then
    if action == "cancel" then
      host.command("cancel", "")
    elseif action == "proceed" and mode == "review" then
      host.command("purchase", "")
    elseif action == "purchase-pending" and mode == "review" then
      host.command("show-pending", "")
    else
      return ""
    end
  elseif action == "catalogue-opening" then
    host.command("select-initial", tostring(value))
  elseif action == "refresh" then
    return state
  elseif action == "scroll" then
    return tostring(math.max(0, math.min(value, count - capacity)))
  elseif action == "select" and value >= 1 and value <= capacity then
    host.command("inspect", tostring(offset + value))
  elseif action == "upgrade" and selected > 0 and quote <= balance then
    host.command(pending and "show-pending" or "review", "")
  else
    return ""
  end
  return state
end

local function button(control, name, x, y, width, height)
  local key = ui .. name
  host.text(id .. control, key .. ".label", "clipped-button", x, y, width, height,
    name, key .. ".tooltip")
end

local function stat_text(key, first, second, probe)
  local function value(field)
    if probe then return 0 end
    local amount = host.number(0, field)
    if field == "memory" then return amount * 8 end
    return amount
  end
  host.integer_arg(first, value(first))
  host.integer_arg(second, value(second))
  return host.format(ui .. key)
end

local function headings()
  for _, name in ipairs({"title", "subtitle", "list.heading", "row.tooltip", "upgrade.label",
    "upgrade.tooltip", "close.label", "close.tooltip", "accessing"}) do
    host.localized(ui .. name)
  end
  host.integer_arg("cost", 0)
  host.localize_ref(host.format(price))
  host.localize_ref(stat_text("stats.left", "cpus", "memory", true))
  local measured = host.localize_ref(stat_text("stats.right", "security", "bandwidth", true))
  local width = measured and 600 or 350
  host.text(id .. "maintitle", ui .. "title", "title", 80, 60, width, measured and 30 or 25, "", "")
  host.text(id .. "subtitle", ui .. "subtitle", "subtitle", 80, measured and 90 or 80,
    width, measured and 25 or 20, "", "")
  return measured
end

local function layout(count, measured)
  local width, height, pitch, cost_width = 220, 15, 20, 0
  if measured then
    cost_width = math.max(40, host.measure_column("quote", price, "cost"))
    width = math.max(330, host.measure_column("name", "", "") + cost_width + 25)
    height = math.max(17, host.line_height(ui .. "close.label") + 2)
    pitch = math.max(20, height + 5)
    assert(width <= 455 and 150 + pitch * (capacity + 1) + height <= 690, "Gateway table exceeds desktop")
  end

  host.text(id .. "title", ui .. "list.heading", "clipped-button", 20, 120, width,
    measured and 20 or 15, "", "")
  host.list(id .. "title ", 20, 140, width, pitch, height, capacity, "select")
  host.row_tip(ui .. "row.tooltip")
  local inner = width - 15
  host.column("name", 5, measured and inner - cost_width - 10 or inner, "", "")
  host.column("quote", measured and width - 10 - cost_width or 5,
    measured and cost_width or inner, price, "cost")
  host.right_align()
  if count > capacity then
    host.scrollbar("changegatewayscroll", 5, 140, pitch * capacity, "scroll",
      ui .. "scroll.up", ui .. "scroll.track", ui .. "scroll.down")
  end
  local y = 150 + pitch * capacity
  button("buy", "upgrade", 20, y, width, height)
  button("close", "close", 20, y + pitch, width, height)

  local x = measured and width + 45 or 245
  host.field(id .. "picture", x, 120, 200, 140, "white")
  if measured then
    host.field(id .. "stats1", x, 270, 700 - x, 60, "")
    host.field(id .. "stats2", x, 335, 700 - x, 60, "")
    host.field(id .. "text", x, 410, 700 - x, 240, "TextBorder")
  else
    host.field(id .. "stats1", x, 270, 110, 30, "")
    host.field(id .. "stats2", x + 110, 270, 110, 30, "")
    host.field(id .. "text", x, 315, 200, 70, "TextBorder")
  end
end

local function stats(control, key, first, second)
  local text = stat_text(key, first, second, false)
  host.caption(id .. control, text, accessing, host.bytes(text) * 50)
end

local function details(selection, initial)
  if initial then host.picture(id .. "picture", "source:1") end
  if selection > 0 then
    host.picture(id .. "picture", "offer:" .. selection)
    stats("stats1", "stats.left", "cpus", "memory")
    stats("stats2", "stats.right", "security", "bandwidth")
    host.caption(id .. "text", host.cell(0, "description"), accessing, 1500)
  elseif initial then
    for _, name in ipairs({"stats1", "stats2", "text"}) do
      host.caption(id .. name, accessing, "", 0)
    end
  end
end

local function confirmation(mode)
  host.field(id .. "text", 40, 130, 400, 250, "none")
  if mode == "pending" then
    host.text_arg("gateway", host.cell(0, "pending"))
    host.caption(id .. "text", host.format(ui .. "pending"), "", 2000)
    button("close", "cancel", 215, 380, 100, 15)
    return
  end

  local quote = host.number(0, "quote")
  host.text_arg("gateway", host.cell(0, "name"))
  host.integer_arg("amount", math.abs(quote))
  local body = host.format(ui .. (quote > 0 and "confirm.cost" or "confirm.credit"))
  if quote < 0 then body = host.append(body, ui .. "confirm.downgrade") end
  host.caption(id .. "text", body, "", 8000)
  button("buy", "proceed", 130, 380, 100, 15)
  button("close", "cancel", 300, 380, 100, 15)
end

local function compose(state, address, initial, count, selected, changed, mode, previous, balance, outcome, selection)
  if initial then
    local measured = headings()
    if mode ~= "" then
      confirmation(mode)
      return "form"
    end
    layout(count, measured)
  end

  local offset = tonumber(state) or previous
  host.range(count, offset)
  for slot = 1, math.min(count - offset, capacity) do
    local index = slot + offset
    local a, b = "DarkPanelA", "DarkPanelB"
    if index % 2 == 0 then a, b = b, a end
    host.record(slot, host.number(index, "quote") > balance, a, b, "PanelBorder", host.selected(index))
  end
  if changed then details(selection, initial) end
  if outcome == "credits" or outcome == "quote" or outcome == "denied" then
    host.alert(ui .. "purchase.title", ui .. "purchase." .. outcome)
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }
