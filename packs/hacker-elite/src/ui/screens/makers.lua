-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:makers."
local members = { "delay", "arundel", "morris", "knottenbelt" }
local normal, selected = 0x1e2e3e, 0x1e526a

local function member_row(member, y, active)
  local id = "makers_" .. member
  host.text(id, prefix .. member .. ".name", "center", 110, y, 310, 48, "", "")
  host.paint_box("fill", active and selected or normal)
  host.on_hover(id, member)
end

local function details(member)
  local key = prefix .. member
  host.text("makers_detail", key .. ".detail", "clipped-body", 478, 298, 420, 180, "", "")
  host.text("makers_name", key .. ".name", "clipped-title", 478, 227, 420, 56, "", "")
  host.reveal_steps(100)
end

local function exit_button()
  local x, y, width, height = 750, 613, 148, 42
  host.underlay(x, y, width, height, 30, 46, 62)
  host.text("makers_exit", prefix .. "exit", "center", x, y, width, height, "exit", "")
  host.paint_box("active-fill", selected)
end

local function open()
  return "ready"
end

local function handle(state, action)
  if action == "exit" then
    host.command("open", "login")
    return state
  end
  for _, member in ipairs(members) do
    if action == member then return member end
  end
  return ""
end

local function compose(state)
  host.use_measured()
  host.underlay(0, 0, 1024, 768, 13, 21, 32)
  host.underlay(458, 208, 460, 284, 30, 46, 62)
  host.text("makers_title", prefix .. "title", "title", 110, 100, 780, 55, "", "")
  for i, member in ipairs(members) do
    member_row(member, 218 + (i - 1) * 64, state == member)
  end
  if state ~= "ready" then details(state) end
  exit_button()
  return "form"
end

return { open = open, handle = handle, compose = compose }
