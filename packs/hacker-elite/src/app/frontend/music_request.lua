-- SPDX-License-Identifier: GPL-3.0-or-later

local starts_playlist = { login = true, loading = true, terminal = true }
local restored_screens = { connection = true, public = true, boot = true, desktop = true }

local function request(previous, current)
  if previous == current then return false end
  return starts_playlist[current] == true
    or ((previous == "login" or previous == "startup") and restored_screens[current] == true)
end

return { request = request }
