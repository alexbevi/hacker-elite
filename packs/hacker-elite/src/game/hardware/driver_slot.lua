-- SPDX-License-Identifier: GPL-3.0-or-later

local free_slot = string.byte(".")

local function select(size, layout)
  local free = 0
  for slot = 1, #layout do
    free = layout:byte(slot) == free_slot and free + 1 or 0
    if free == size then return slot - size end
  end
  return -1
end

return { select = select }
