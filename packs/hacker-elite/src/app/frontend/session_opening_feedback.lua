-- SPDX-License-Identifier: GPL-3.0-or-later

local changed = {
  aliased = true,
  checkpoint = true,
  ["conflicting-generations"] = true,
  ["not-regular"] = true,
  record = true,
  ["stale-generation"] = true,
}

local content_limit = {
  ["heap-limit"] = true,
  ["host-call-limit"] = true,
  ["instruction-limit"] = true,
}

local phase_reason = {
  boot = "prepare_boot",
  content = "prepare_content",
  desktop = "prepare_desktop",
  resources = "read_resources",
  storage = "no_storage",
}

local function handle(source, phase, storage, record, script, cleanup)
  if cleanup then return "cleanup_failed" end
  if record == "unsupported-provider-state" then return "session_state" end
  if changed[storage] then return "session_changed" end
  if content_limit[script] then return "content_limit" end
  if phase == "destination" and source == "login" then return "destination_failed" end
  return phase_reason[phase] or "session_failed"
end

return { handle = handle }
