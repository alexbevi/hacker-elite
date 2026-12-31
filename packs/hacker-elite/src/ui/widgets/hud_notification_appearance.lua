-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(_, pointer, selected)
  if selected then return pointer == "pressed" and "normal" or "pressed" end
  return pointer
end

return {select = select}
