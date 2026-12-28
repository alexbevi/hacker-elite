-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(refresh, cues, memory, disconnect)
  if refresh then host.prepare_refresh() end
  if cues then host.prepare_cues() end
  if disconnect then return "disconnect" end
  if memory then return "memory-and-remote" end
  return "remote"
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
