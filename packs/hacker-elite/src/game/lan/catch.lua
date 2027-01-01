-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  host.select_investigator("missions.npc-dispatch")
  host.assign_investigation()
  host.queue_npc_attempt("npc-attempt")
  host.disconnect()
  return nil
end

return { run = run }
