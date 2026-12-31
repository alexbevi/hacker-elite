-- SPDX-License-Identifier: GPL-3.0-or-later

local function seed_allowed(ratings_known, accounts_known, inboxes_known)
  return ratings_known and accounts_known and inboxes_known
end

return { seed_allowed = seed_allowed }
