-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  Revelation = "revelation-release",
  Pack_Revelation = "revelation-release",
  Pack_Faith = "faith",
}

local function select(title)
  if title == "Faith" then return "unavailable" end
  return capabilities[title] or "legacy"
end

return {select = select}
