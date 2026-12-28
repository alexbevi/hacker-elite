-- SPDX-License-Identifier: GPL-3.0-or-later
local function availability(director, admin)
  return (director and "1" or "0") .. (admin and "1" or "0")
end

local function handle(action, director, admin, director_saved, admin_saved)
  if action == "open" then
    return availability(director and not director_saved, admin and not admin_saved)
  end
  assert(action == "director" or action == "administrator")
  return availability(director and action ~= "director", admin and action ~= "administrator")
end

local function empty()
  return ""
end

return { open = empty, handle = handle, compose = empty }
