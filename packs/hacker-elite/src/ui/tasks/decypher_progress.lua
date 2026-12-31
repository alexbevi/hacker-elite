-- SPDX-License-Identifier: GPL-3.0-or-later

local progress = (...).extended_progress

local function handle(work, landing, required, completed)
  if work then host.set_width(progress.width(required, completed, 120, 0)) end
  if landing then
    host.move_with("float-rate", 1000)
    return "working"
  end
  return ""
end

return { handle = handle }
