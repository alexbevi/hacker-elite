-- SPDX-License-Identifier: GPL-3.0-or-later
local administration = {"host.admin", "administration-cypher", "administration-menu", "security"}

local destinations = {
  ["files.list"] = "files.list",
  ["logs.read"] = "logs.read",
}

local function handle(site, admin, operation, ...)
  local destination = destinations[operation]
  if destination then return operation .. " " .. destination end
  if operation ~= "host.admin" then return operation end
  local offered = {}
  for _, child in ipairs({...}) do offered[child] = true end
  for _, child in ipairs(administration) do
    if offered[child] then return child end
  end
  return ""
end

return {handle = handle}
