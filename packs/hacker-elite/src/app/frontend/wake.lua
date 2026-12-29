-- SPDX-License-Identifier: GPL-3.0-or-later

local function wake(now, animation, opening_clock, _, saving, autosave, world_held, audio_delay, screen, operation, remote_delay)
  local delay = autosave and (1000 - now % 1000) or nil
  if animation or opening_clock or saving or world_held then
    delay = math.min(delay or 16, 16)
  end
  if audio_delay > 0 then
    delay = math.min(delay or audio_delay, audio_delay)
  end
  if remote_delay > 0 then
    delay = math.min(delay or remote_delay, remote_delay)
  end
  return delay
end

return {wake = wake}
