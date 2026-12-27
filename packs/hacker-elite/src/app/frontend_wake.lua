-- SPDX-License-Identifier: GPL-3.0-or-later

local function wake(now, animation, opening_clock, music, saving, autosave, world_held)
  if animation or opening_clock or music or saving or world_held then return 16 end
  if autosave then return 1000 - now % 1000 end
  return nil
end

return {wake = wake}
