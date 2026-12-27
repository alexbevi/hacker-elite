-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  Log_Deleter = "log-deleter",
  Log_UnDeleter = "log-undeleter",
  Log_Modifier = "log-modifier",
}

local function select(title)
  return capabilities[title] or "legacy"
end

return {select = select}
