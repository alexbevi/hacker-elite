-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(method)
  assert(method == "userid" or method == "password", "Unknown authentication cue source")
  host.play("login.wav", 25)
  return ""
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
