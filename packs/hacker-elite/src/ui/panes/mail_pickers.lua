-- SPDX-License-Identifier: GPL-3.0-or-later
local picker = {}

local function rows(count, empty, label, tooltip, reveal)
  if count == 0 then
    host.row(0, empty, "", "", 0, 0)
    return
  end
  local step = 500 // count
  for i = 1, count do
    local duration = reveal and #host.value(i) * 50 or 0
    host.row(i, label, "value", tooltip, (i - 1) * step, duration)
  end
end

function picker.compose(mode, count, key)
  if mode == "contacts" then
    host.picker("sendmail_addressbook", 578, 210, 140, 15, 20)
    rows(count, key .. "address.empty", key .. "address.contact", key .. "address.tooltip", true)
  elseif mode == "files" then
    host.picker("sendmail_file", 598, 683, 120, 15, -17)
    rows(count, key .. "files.empty", key .. "files.title", key .. "files.tooltip", false)
  else
    return ""
  end
  return "picker"
end

function picker.action(action, contacts, files)
  if action == "contacts" then return contacts and "hide-contacts" or "contacts" end
  if action == "files" then return files and "hide-files" or "files" end
  if action == "selected-contact" and contacts then return "address" end
  if action == "selected-file" and files then return "attach" end
end

return picker
