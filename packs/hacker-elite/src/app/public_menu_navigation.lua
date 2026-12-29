-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(site, requested, ...)
  for _, destination in ipairs({...}) do
    if destination == requested then return destination end
  end
  return ""
end

return {handle = handle}
