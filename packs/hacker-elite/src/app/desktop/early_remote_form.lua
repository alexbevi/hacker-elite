-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(kind, enter, running)
  if kind == "gateway-form" or kind == "public-menu" or kind == "routed-service" then
    return "form"
  end
  if not enter then return "controls" end
  if kind == "computer" then return "form" end
  if kind == "service-welcome" or kind == "service-topic" then
    return running and "form" or "ignore"
  end
  return "controls"
end

return {route = route}
