-- SPDX-License-Identifier: GPL-3.0-or-later

local function dispatch(prepare)
  local consumed = prepare()
  host.complete_npc_attempt(consumed)
  return nil
end

return {dispatch = dispatch}
