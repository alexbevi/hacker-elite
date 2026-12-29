-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(source, requested, connected)
  if connected or requested == "" or #requested > 128 then return "" end
  host.command("form", requested)
  return source
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
