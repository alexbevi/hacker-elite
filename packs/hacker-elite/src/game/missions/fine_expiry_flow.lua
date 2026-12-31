-- SPDX-License-Identifier: GPL-3.0-or-later
local effects = (...).fine_expiry_effects

local function run()
  effects.apply_selected()
  return nil
end

return {run = run}
