-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:software.market.ui."

local function open()
  return "ready"
end

local function handle(state, action, running, value, count, selected)
  if action == "select" then
    host.command("inspect", "23:1")
  elseif action == "requote" then
    return state
  elseif action == "reject" then
    return "reject"
  elseif action == "return" and selected == 23 then
    host.command("purchase", "")
  elseif action == "escape" then
    host.command("close", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, balance, outcome)
  assert(not host.command)
  if initial then
    host.list("offer_", 32, 80, 420, 30, 25, 1, "select")
    host.column("cost", 0, 60, prefix .. "cost", "cost")
    host.column("name", 80, 320, "", "")
    host.scrollbar("offers", 460, 80, 60, "scroll",
      prefix .. "scroll.up", prefix .. "scroll.track", prefix .. "scroll.down")
    host.panel("details", 32, 170, 420, 116)
    host.text("reject", prefix .. "purchase.label", "button", 32, 300, 140, 20, "reject", "")
  end
  host.range(count, 22)
  host.record(1, false, "", "", "PanelBorder", selected)
  if outcome ~= "" then
    host.display(prefix .. "feedback." .. outcome, 0)
    if state == "reject" then
      host.play("failure.wav", 25)
      error("rejected checkout preview")
    end
  elseif changed then
    host.display(host.cell(0, "name"), 20)
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }
