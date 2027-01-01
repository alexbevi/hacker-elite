-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(adapter, event)
  if adapter == "bank-menu" or adapter == "company-contacts" then
    return event == "key-down" and "deliver" or ""
  end
  if adapter == "editable-page" then return "deliver-refresh" end
  if adapter == "page" then return "deliver" end
  return ""
end

return {route = route}
