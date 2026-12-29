-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare_actors(needs_npc_facts)
  if needs_npc_facts then host.prepare_npc_facts() end
  host.index_actors()
  host.prepare_ratings()
  host.prepare_connections()
  host.prepare_incoming_mail()
end

local function prepare(needs_npc_facts)
  prepare_actors(needs_npc_facts)
  host.prepare_security_and_mail()
  host.restore_gateway()
  host.prepare_board()
  host.restore_company_officials()
  host.prepare_contacts()
  host.restore_schedule()
  return nil
end

return { prepare = prepare }
