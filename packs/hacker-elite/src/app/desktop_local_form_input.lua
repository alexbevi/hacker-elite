-- SPDX-License-Identifier: GPL-3.0-or-later

local observers = {
  notification = "notification-pane",
  memory = "memory-pane",
}

local function route(form, enter, modal, cleanup)
  if form == "composer" then
    if enter then return "composer-enter" end
    return "composer-edit"
  end
  if modal and not cleanup then return "" end
  return observers[form] or ""
end

return {route = route}
