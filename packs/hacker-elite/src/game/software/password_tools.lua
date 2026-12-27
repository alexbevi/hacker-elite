-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(title, version)
  if title == "Password_Breaker" then return "password-breaker" end
  if title == "Dictionary_Hacker" and version == 1 then return "dictionary-hacker" end
  return "legacy"
end

return {select = select}
