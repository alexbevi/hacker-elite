-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.value("/0/expired/0") == "1", "The named expiry rule did not select the future fine")
  assert(host.value("/0/remaining/0") == "2", "The named rule changed a non-fine assignment")
  assert(host.value("/1/error") == "true", "The direct flow accepted a failed second follow-up")
  return nil
end

return {run = run}
