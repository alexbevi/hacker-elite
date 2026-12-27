-- SPDX-License-Identifier: GPL-3.0-or-later

local login_landings = { welcome = true, userid = true, challenges = true }

local function handle(_, landing)
  if login_landings[landing] then
    host.cache("login.wav")
  end
  return ""
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
