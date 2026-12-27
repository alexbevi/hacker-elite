-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  Revelation = "revelation-release",
  Faith = "faith",
}

local function select(title)
  return capabilities[title] or "legacy"
end

return {select = select}
