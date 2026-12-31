-- SPDX-License-Identifier: GPL-3.0-or-later

local function visited(marker)
  return marker ~= 0
end

local function visits(company)
  if company ~= "ARC" or visited(host.campaign_state_get("site-visited", 0)) then
    return false
  end
  host.campaign_state_set("site-visited", 1)
  return true
end

local function legacy_visit()
  if not visited(host.visit_marker()) and host.legacy_company_matches() then
    host.set_visit_marker(1)
  end
  return nil
end

return { visits = visits, legacy_visit = legacy_visit, visited = visited }
