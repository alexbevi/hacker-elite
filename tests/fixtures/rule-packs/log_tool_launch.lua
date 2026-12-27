-- SPDX-License-Identifier: GPL-3.0-or-later

local capabilities = {
  Pack_Log_Delete = "log-deleter",
  Pack_Log_Recover = "log-undeleter",
  Pack_Log_Edit = "log-modifier",
}

local function select(title)
  if title == "Log_Modifier" then return "unavailable" end
  return capabilities[title] or "legacy"
end

return {select = select}
