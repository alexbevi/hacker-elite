-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(site, requested, ...)
  local userid = site .. ".userid"
  for _, operation in ipairs({ ... }) do
    if requested == operation or (requested == "" and (operation == "challenges" or operation == userid)) then
      return operation
    end
  end
  return ""
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
