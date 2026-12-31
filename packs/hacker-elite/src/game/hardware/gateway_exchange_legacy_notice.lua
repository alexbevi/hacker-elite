-- SPDX-License-Identifier: GPL-3.0-or-later

local notices = (...).gateway_exchange_notices

local function describe(stage)
  host.notice(notices.recipe(stage))
  return nil
end

local function admits_removal(items)
  return items ~= ""
end

return {describe = describe, admits_removal = admits_removal}
