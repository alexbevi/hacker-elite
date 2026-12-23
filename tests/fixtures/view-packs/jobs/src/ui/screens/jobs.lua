-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:mission.board.ui."

local function open()
  return "single"
end

local function handle(state, action)
  if action == "choose" then
    host.command("inspect", "1")
  elseif action == "take" then
    host.command("accept", "")
  elseif action ~= "refresh" then
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, rank, operation, outcome)
  if initial then
    host.list("job_", 40, 120, 500, 20, 17, 1, "choose")
    host.scrollbar("jobs", 555, 120, 80, "move", ui .. "scroll.up", ui .. "scroll.track", ui .. "scroll.down")
    host.panel("brief", 40, 150, 500, 100)
    host.text("take", ui .. "accept.label", "button", 40, 260, 160, 20, "take", "")
  end
  host.range(count, 0)
  local subject = host.cell(1, "subject")
  if host.number(1, "minimum") == -1 then
    assert(subject == "" and (not selected or host.cell(0, "details") == ""))
    subject = ui .. "encrypted"
  end
  host.pair(1, 255, "", "", "PanelBorder", ui .. "subject.label", 5, subject, 110)
  if selected then host.display(host.cell(0, "details"), 0) end
  if operation == "accept" and outcome == "accepted" then error("rejected admission preview") end
  return "list"
end

return { open = open, handle = handle, compose = compose }
