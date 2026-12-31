-- SPDX-License-Identifier: GPL-3.0-or-later

local function seed_allowed(company_world_known, _)
  return company_world_known
end

return { seed_allowed = seed_allowed }
