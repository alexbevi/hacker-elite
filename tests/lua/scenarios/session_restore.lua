-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_route(live_connected, restored_connected, hops, host_address, same_saved_route)
  assert(live_connected, "Restore preparation disconnected the active session")
  assert(not restored_connected and hops == 1 and host_address == "127.0.0.1",
         "The restored session did not reset its live route")
  assert(same_saved_route, "Restore preparation discarded the saved route")
  return nil
end

return { check_route = check_route }
