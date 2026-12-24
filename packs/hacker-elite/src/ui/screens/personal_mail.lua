-- SPDX-License-Identifier: GPL-3.0-or-later
local widgets = ...
local controls = { title = "messagescreen_maintitle", subtitle = "messagescreen_subtitle" }
local prefix = "hacker-elite:public-service.plot-personal."
local mail = prefix .. "mail."
local row_actions = {"view", "cancel"}

local function open()
  return "mail"
end

local function handle(state, action, running, reading, first, capacity, last)
  if widgets.welcome.accepted(action, "back", running) then
    host.command(reading and "back" or "menu", "")
    return state
  end
  if reading then
    if last == 0 then return "" end
    if action == "page-up" then
      host.command("line", tostring(math.max(0, first - capacity)))
    elseif action == "page-down" then
      host.command("line", tostring(math.min(last, first + capacity)))
    else
      return ""
    end
    return state
  end
  for _, name in ipairs(row_actions) do
    if string.sub(action, 1, #name + 1) == name .. " " then
      host.command(name, string.sub(action, #name + 2))
      return state
    end
  end
  return ""
end

local function recipient(index)
  host.string_arg("recipient", host.value(index, "recipient", 0))
  return host.format(mail .. "recipient")
end

local function field(name, text, y, width, height)
  host.text("personal-mail-" .. name, text, "clipped-body", 57, y, width, height, "", "")
end

local function button(name, suffix, x, y, width)
  local action = name .. suffix
  host.text("personal-mail-" .. action, mail .. name, "button", x, y, width, 27, action, "")
end

local function queue(count)
  for i = 1, count do
    local suffix = " " .. host.value(i, "id", 0)
    local y = 116 + (i - 1) * 58
    field("subject" .. suffix, host.cell(i, "subject"), y, 212, 23)
    field("recipient" .. suffix, recipient(i), y + 23, 212, 23)
    button("view", suffix, 278, y + 8, 65)
    button("cancel", suffix, 351, y + 8, 84)
  end
end

local function reader()
  field("recipient", recipient(1), 118, 380, 22)
  field("subject", host.cell(1, "subject"), 143, 380, 23)
  field("body", host.cell(1, "body"), 174, 380, 177)
  if host.paginate() then
    button("page-up", "", 57, 365, 100)
    button("page-down", "", 169, 365, 100)
  end
end

local function compose(state, address, initial, count, reading, changed, owner)
  host.use_measured()
  local title = widgets.service_message.title("plot-personal", owner)
  widgets.menu.heading(title, prefix .. "topic.mail.title", controls)
  if reading then reader() else queue(count) end
  local back = reading and mail .. "back" or prefix .. "topic.back"
  host.text("messagescreen_click 1 " .. address, back, "button", 288, 365, 134, 27, "back", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
