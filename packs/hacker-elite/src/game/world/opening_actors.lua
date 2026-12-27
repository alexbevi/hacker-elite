-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare(needs_npc_facts)
  if needs_npc_facts then
    host.prepare_npc_facts()
  end
  host.index_actors()
  host.prepare_ratings()
  host.prepare_connections()
  host.prepare_incoming_mail()
  return nil
end

return {prepare = prepare}
