-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(source, requested)
  if requested == "gateway.links" then
    host.command("saved-links", "")
  elseif requested == "public-server.menu" then
    host.command("public-server", requested)
  else
    return ""
  end
  return source
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
