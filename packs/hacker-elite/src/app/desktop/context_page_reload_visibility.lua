-- SPDX-License-Identifier: GPL-3.0-or-later

local function eligible(owner, operation, expanded_map)
  return not expanded_map
end

return {eligible = eligible}
