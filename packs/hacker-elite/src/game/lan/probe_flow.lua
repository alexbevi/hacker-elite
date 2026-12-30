-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(moment, stage, identified, links_ready, required, completed)
  if moment == "before" then
    if stage == "links" and not links_ready then return "unavailable" end
    return "discover"
  end
  if stage == "system" and identified then
    return links_ready and "links" or "unavailable"
  end
  return completed == required and "finish" or "continue"
end

return { choose = choose }
