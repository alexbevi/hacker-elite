-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.plot-personal.mail."

local function open()
  return "preview"
end

local function handle(state, action)
  if action == "past-end" then
    host.command("line", "99999")
  elseif action == "cancel" then
    host.command("cancel", "20")
  elseif action == "back" then
    host.command("back", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, reading)
  host.use_measured()
  if reading then
    assert(count == 1 and host.selected(1))
    host.text("preview-body", host.cell(1, "body"), "clipped-body", 57, 174, 380, 177, "", "")
    host.paginate()
    host.text("past-end", prefix .. "page-down", "button", 57, 365, 100, 27, "past-end", "")
    host.text("preview-back", prefix .. "back", "button", 288, 365, 134, 27, "back", "")
  else
    if count == 1 then host.region("only-row", 0, 0, 1, 1, "", "") end
    for i = 1, count do
      local id = host.value(i, "id", 0)
      host.text("preview-row " .. id, host.cell(i, "subject"), "clipped-body", 57, 80 + i * 40, 300, 24, "", "")
    end
  end
  host.text("preview-cancel", prefix .. "cancel", "button", 169, 365, 100, 27, "cancel", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
