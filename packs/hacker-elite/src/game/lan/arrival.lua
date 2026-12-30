-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(_, destination, has_challenge)
  if destination == "file-server" then return "retain" end
  if not has_challenge or destination == "log-server" then return "status" end
  if destination == "modem" then return "password" end
  return "pending"
end

return {select = select}
