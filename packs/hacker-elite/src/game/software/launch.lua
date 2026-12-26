-- SPDX-License-Identifier: GPL-3.0-or-later

local probe_versions = {[1] = true, [2] = true, [3] = true}

local function select(title, version)
  if title == "IP_Lookup" then
    return "ip-lookup"
  end
  if title == "IP_Probe" then
    return probe_versions[version] and "ip-probe" or "unavailable"
  end
  return "legacy"
end

return {select = select}
