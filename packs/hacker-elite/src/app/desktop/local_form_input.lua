-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(form, enter, modal, cleanup, _, snapshot)
  if snapshot == "mail-draft" then
    if enter then return "composer-enter" end
    return "composer-edit"
  end
  if modal and not cleanup then return "" end
  if snapshot == "gateway-files" then return "memory-pane" end
  if form == "notification" then return "notification-pane" end
  return ""
end

return {route = route}
