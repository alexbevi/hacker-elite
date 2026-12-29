-- SPDX-License-Identifier: GPL-3.0-or-later

local function repair(fact, apply)
  if not host.has_saved_fact(fact) then apply() end
end

local function prepare(has_world_source, registered_player)
  repair("remote_files", host.repair_remote_files)
  if has_world_source then
    repair("companies", host.repair_companies)
    repair("population", host.repair_population)
    repair("social_security", host.repair_social_security)
    repair("initialized_computers", host.repair_initialized_computers)
    repair("criminal_records", host.repair_criminal_records)
    repair("financial_records", host.repair_financial_records)
    host.prepare_password_challenges()
  end
  host.recover_service_roles()
  if registered_player then host.prepare_player_accounts() end
  host.prepare_administration()
  return nil
end

return { prepare = prepare }
