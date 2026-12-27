-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  Pack_Decrypter = "decrypter",
  Pack_Decypher = "decypher",
}

local function select(title)
  if title == "Decypher" then return "unavailable" end
  return capabilities[title] or "legacy"
end

return {select = select}
