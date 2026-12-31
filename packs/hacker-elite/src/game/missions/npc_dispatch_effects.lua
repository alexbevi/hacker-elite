-- SPDX-License-Identifier: GPL-3.0-or-later

local function dispatch(prepare)
  if prepare() then host.queue_npc_dispatch_attempt() end
  host.complete_npc_dispatch()
end

return {dispatch = dispatch}
