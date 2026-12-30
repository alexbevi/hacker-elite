-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:hardware.market.ui."

local function open()
  return "0"
end

local function handle(state, action, running, value)
  if action == "processors" then
    host.command("browse", "cpu")
  elseif action == "reject" then
    host.command("browse", "memory")
  elseif action == "scroll" then
    return tostring(value)
  elseif action == "select" then
    host.command("inspect", tostring(tonumber(state) + value))
  elseif action == "buy" then
    host.command("purchase", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, category, amount, balance, outcome)
  if category == "" then
    host.text("processors", ui .. "cpu", "button", 40, 80, 200, 20, "processors", "")
    host.text("bad_category", ui .. "memory", "button", 40, 110, 200, 20, "reject", "")
    return "selector"
  elseif category == "memory" then
    host.text("partial", ui .. "memory", "button", 40, 80, 200, 20, "buy", "")
    error("rejected category preview")
  end
  if initial then
    host.list("part_", 40, 80, 330, 20, 17, 1, "select")
    host.scrollbar("parts", 380, 80, 120, "scroll",
      ui .. "scroll.up", ui .. "details.tooltip", ui .. "scroll.down")
    host.column("price", 0, 100, ui .. "price", "price")
    host.panel("preview", 40, 130, 330, 100)
    host.text("buy", ui .. "order", "button", 40, 260, 140, 20, "buy", "")
  end
  local offset = tonumber(state)
  host.range(count, offset)
  local dim = host.number(offset + 1, "price") > balance
  host.record(1, dim, "", "", "PanelBorder", selected)
  if outcome == "credits" then
    host.display(ui .. "credits", 0)
  elseif outcome ~= "" then
    assert(outcome == "ordered")
    host.display(ui .. "ordered", 0)
    error("rejected hardware preview")
  elseif changed then
    host.display(ui .. "cpu", 0)
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }
