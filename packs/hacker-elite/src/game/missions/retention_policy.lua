-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("missions.log-bank-retention", "missions.news-retention")
  return nil
end

return {select = select}
