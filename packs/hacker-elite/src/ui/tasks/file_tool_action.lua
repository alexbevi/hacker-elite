-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function handle(_, pending)
  if pending == "start" then
    return host.start_allowed() and pending or ""
  end
  return host.window_allowed() and pending or ""
end

return {open = empty, handle = handle, compose = empty}
