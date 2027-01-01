-- SPDX-License-Identifier: GPL-3.0-or-later

local input = (...).local_form_routes

local function route(form, enter, _, _, operation, snapshot)
  return input.route(form, enter, false, true, operation, snapshot)
end

return {route = route}
