-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(starting, endpoint, ready, settling, required, completed)
  if starting then
    return (ready or endpoint == "non-lan") and "start" or "unavailable"
  end
  if settling then return "finish-empty" end
  if completed == required then return "finish" end
  if endpoint == "non-lan" then return "settle-empty" end
  return "discover"
end

return { choose = choose }
