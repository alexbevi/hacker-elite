-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).board_housekeeping_effects

local function run()
  effects.apply(host.prepare_board_housekeeping)
  return nil
end

return {run = run}
