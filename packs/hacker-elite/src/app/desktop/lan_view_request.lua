-- SPDX-License-Identifier: GPL-3.0-or-later

local function toggle(target, open)
  return target .. (open and ":close" or ":open")
end

local function handle(modal, retained, remote, retained_open, remote_open)
  if modal then return "" end
  if retained then return toggle("retained", retained_open) end
  if remote then return toggle("remote", remote_open) end
  return ""
end

return {handle = handle}
