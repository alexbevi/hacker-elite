-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:gateway.catalogue.ui."

local function open()
  return "single"
end

local function handle(state, action, running, value, count, selected, offset, quote, balance, mode, pending)
  if action == "catalogue-opening" then
    assert(value == 1, "Initial catalogue facts lost the installed model")
    host.command("select-initial", "2")
  elseif action == "choose" then
    host.command("inspect", "2")
  elseif action == "review" and pending then
    assert(selected == 2, "Pending upgrade lost the selected model")
    return ""
  elseif action == "review" or action == "purchase" then
    host.command(action, "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, mode, offset, balance, outcome, selection)
  if mode == "review" then
    host.text("submit", ui .. "proceed.label", "button", 80, 140, 160, 20, "purchase", "")
    return "form"
  end
  if initial then
    host.list("model_", 40, 120, 220, 20, 17, 1, "choose")
    host.column("quote", 0, 120, ui .. "price", "cost")
    host.text("review", ui .. "upgrade.label", "button", 40, 180, 160, 20, "review", "")
    host.field("comparison", 290, 120, 200, 140, "white")
    host.picture("comparison", "offer:1")
  end
  host.range(count, 1)
  if initial then assert(selection == 2 and host.selected(2), "Opening lost the replacement's selected offer") end
  host.record(1, false, "", "", "PanelBorder", host.selected(2))
  if outcome == "ordered" then error("rejected exchange preview") end
  if outcome == "pending" then assert(host.selected(2), "Pending checkout lost the selected model") end
  return "list"
end

return { open = open, handle = handle, compose = compose }
