-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).npc_attempt_effects

local function run()
  return effects.dispatch(host.prepare_npc_attempt)
end

return {run = run}
