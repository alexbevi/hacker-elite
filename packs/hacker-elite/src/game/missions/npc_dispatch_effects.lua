-- SPDX-License-Identifier: GPL-3.0-or-later

local function dispatch(prepare, queue_attempt)
  if prepare() then queue_attempt() end
  host.complete_npc_dispatch()
end

return {dispatch = dispatch}
