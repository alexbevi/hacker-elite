-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).actor_account_effects

local function run()
  effects.apply(host.prepare_actor_account_effects)
  return nil
end

return {run = run}
