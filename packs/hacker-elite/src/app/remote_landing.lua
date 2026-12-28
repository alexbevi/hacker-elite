-- SPDX-License-Identifier: GPL-3.0-or-later

local landings = (...).remote_landings

local function select_landing(site, requested, legacy_challenges)
  local adapter, operation, audio = landings.resolve(site, requested, legacy_challenges)
  if adapter then host.present(adapter, operation, audio) end
  return ""
end

return {handle = select_landing}
