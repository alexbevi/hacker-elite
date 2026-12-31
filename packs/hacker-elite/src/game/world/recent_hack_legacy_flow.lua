-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).recent_hack_effects

local function run()
  effects.apply(host.prepare_recent_hack_updates)
  return nil
end

return {run = run}
