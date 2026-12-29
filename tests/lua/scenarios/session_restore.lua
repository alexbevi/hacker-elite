-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_route(live_connected, restored_connected, hops, host_address, same_saved_route)
  assert(live_connected, "Restore preparation disconnected the active session")
  assert(not restored_connected and hops == 1 and host_address == "127.0.0.1",
         "The restored session did not reset its live route")
  assert(same_saved_route, "Restore preparation discarded the saved route")
  return nil
end

local function check_legacy_repair(had_files, repaired_files, generated_world, kept_date, bank_files)
  assert(not had_files and repaired_files and bank_files == 3, "The legacy file repair did not restore the bank")
  assert(not generated_world and kept_date, "An unmounted repair generated a world or changed the date")
  return nil
end

return { check_route = check_route, check_legacy_repair = check_legacy_repair }
