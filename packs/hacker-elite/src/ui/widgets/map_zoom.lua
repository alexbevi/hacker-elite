-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(action, current, pointer_offset, width, step)
  if action == "zoom" then
    if pointer_offset then return pointer_offset / width * 3 + 1 end
    return nil
  end
  if action == "zoom-in" then return current + step end
  if action == "zoom-out" then return current - step end
end

return { select = select }
