-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(source, action, customer, ...)
  for _, destination in ipairs({...}) do
    if destination == action then return destination end
  end
  return ""
end

return {handle = handle}
