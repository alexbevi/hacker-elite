-- SPDX-License-Identifier: GPL-3.0-or-later

local notices = (...).gateway_exchange_notices

local function describe(stage)
  host.notice(notices.recipe(stage))
  return nil
end

return {describe = describe}
