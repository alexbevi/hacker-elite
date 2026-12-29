-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(source, requested, connected)
  if connected or requested ~= "gateway.links" then return "" end
  host.command("saved-links", "tutorial")
  return source
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
