-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(owner, enter, running, modal)
  if owner == "public-editor" then
    if modal then return "controls" end
    if enter and not running then return "ignore" end
  end
  return "form"
end

return {route = route}
