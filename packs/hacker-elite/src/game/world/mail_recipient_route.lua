-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(_, from_inbox, from_player)
  if from_player then return "report" end
  if from_inbox then return "notice" end
  return "ordinary"
end

return { route = route }
