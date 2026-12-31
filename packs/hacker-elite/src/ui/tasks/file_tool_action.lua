-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function handle(capability, pending)
  local allowed
  if pending == "start" then
    allowed = host.start_allowed()
  else
    allowed = host.window_allowed()
  end
  if allowed then host.command(pending, "") end
  return capability
end

return {open = empty, handle = handle, compose = empty}
