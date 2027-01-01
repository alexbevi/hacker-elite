-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).npc_dispatch_effects

local function run()
  effects.dispatch(host.prepare_npc_dispatch, host.queue_npc_dispatch_attempt)
  return nil
end

return {run = run}
