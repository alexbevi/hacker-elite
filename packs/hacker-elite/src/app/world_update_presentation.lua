-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(refresh, cues, _, disconnect, memory_open, files_changed)
  if refresh then host.prepare_refresh() end
  if cues then host.prepare_cues() end
  if disconnect then return "disconnect" end
  if refresh and memory_open and files_changed then return "memory-and-remote" end
  return "remote"
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
