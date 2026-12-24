-- SPDX-License-Identifier: GPL-3.0-or-later
local pane = (...).inspection
local key = "hacker-elite:desktop.hardware."

local function value(field)
  return host.number(0, field)
end

local function total_speed()
  local sum = 0
  for i = 1, value("cpu_count") do sum = sum + host.cpu(i) end
  return sum
end

local function statistic(id, y, pattern, argument, amount)
  host.integer_arg(argument, amount)
  pane.caption(id, host.format(key .. pattern), 728, y, 286, 15)
end

local function equipment(kind, empty_suffix)
  local items = {}
  for i = 1, value(kind .. "_count") do items[i] = host.equipment(kind, i) end
  local text
  if #items == 0 then
    text = host.message_text(key .. "none") .. empty_suffix
  else
    text = table.concat(items, "\n") .. "\n"
  end
  host.string_arg("items", text)
  return host.format(key .. kind)
end

local function compose()
  pane.frame("hw_title", key)
  pane.heading("hw_hardwaretitle", key .. "heading.hardware", 768, 227)
  statistic("hw_cpu", 257, "cpu", "speed", total_speed())
  statistic("hw_modem", 272, "bandwidth", "bandwidth", math.min(value("modem"), value("bandwidth")))
  statistic("hw_memory", 287, "memory", "memory", value("memory"))
  pane.caption("hw_hardware", equipment("devices", ""), 728, 317, 286, 240, 1000)
  pane.heading("hw_hudupgradestitle", key .. "heading.upgrades", 748, 477)
  pane.caption("hw_hudupgrades", equipment("upgrades", "\n"), 728, 497, 286, 60)
  host.text("hw_showgateway", key .. "layout", "button", 728, 649, 289, 15, "layout", key .. "layout.tooltip")
  return "form"
end

local function handle(state, action)
  if action ~= "layout" then return pane.handle(state, action) end
  host.command("layout", "")
  return state
end

return { open = pane.open, compose = compose, handle = handle }
