-- SPDX-License-Identifier: GPL-3.0-or-later
local function allow(locked, restricted, matches_subnet)
  return not locked and (not restricted or matches_subnet)
end

return {allow = allow}
