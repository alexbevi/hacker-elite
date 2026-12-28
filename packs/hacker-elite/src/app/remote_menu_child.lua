-- SPDX-License-Identifier: GPL-3.0-or-later
local administration = {"host.admin", "administration-cypher", "administration-menu", "security"}

local function handle(site, admin, operation, ...)
  if operation ~= "host.admin" then return operation end
  local offered = {}
  for _, child in ipairs({...}) do offered[child] = true end
  for _, child in ipairs(administration) do
    if offered[child] then return child end
  end
  return ""
end

return {handle = handle}
