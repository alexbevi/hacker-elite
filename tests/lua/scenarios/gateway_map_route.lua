-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.registration_route() == "fixture.registration")
  assert(host.screen() == "fixture.map" and host.saved_slot() == -1)
  host.choose()
  assert(host.screen() == "gateway.selected" and host.saved_slot() == 3)
  assert(host.saved_coordinate_schema() == 3)
  return nil
end

return {run = run}
