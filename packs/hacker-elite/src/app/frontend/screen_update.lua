-- SPDX-License-Identifier: GPL-3.0-or-later

local function update(_, _, has_transition)
  if has_transition then return "advance transition" end
  return "advance"
end

return {update = update}
