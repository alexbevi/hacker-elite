-- SPDX-License-Identifier: GPL-3.0-or-later

local function change_location(action, count, clicked)
  local found = false
  for i = 1, count do
    if host.address(i) == clicked then
      found = true
    else
      host.keep(i)
    end
  end
  assert(found == (action == "remove"), "Invalid route membership change")
  if action == "append" then host.insert_clicked() end
end

local function plan(action, count, clicked)
  if action == "reset" then
    host.keep(1)
  elseif action == "load" then
    for i = 1, count do host.keep(i) end
  else
    change_location(action, count, clicked)
  end
  return "route"
end

return { plan = plan }
