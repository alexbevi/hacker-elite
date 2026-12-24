-- SPDX-License-Identifier: GPL-3.0-or-later
local titles = {
  login = "hacker-elite:ui.load.title",
  gateway = "hacker-elite:ui.action.failed.title",
}

local profile = {
  unavailable = "unavailable",
  invalid_name = "invalid-name",
  io_error = "read-failed",
  not_regular = "read-failed",
  unsupported_format = "unsupported",
  unsupported_version = "version",
  encoded_size_limit = "corrupt",
  invalid_compression = "corrupt",
  invalid_size = "corrupt",
  checksum_mismatch = "corrupt",
  invalid_fields = "corrupt",
  name_mismatch = "corrupt",
  completion_mismatch = "corrupt",
  legacy_profile = "legacy-import",
  unsupported_state = "state-unavailable",
  destination_failed = "destination-failed",
}

local session = {
  session_failed = "failed",
  no_storage = "unavailable",
  read_resources = "resources",
  prepare_content = "content",
  content_limit = "content-limit",
  prepare_desktop = "desktop-failed",
  prepare_boot = "boot-failed",
  session_state = "state-unavailable",
  session_changed = "changed",
}

local checkpoint = {
  gateway_mismatch = "completion.mismatch",
  gateway_failed = "completion.failed",
  cleanup_failed = "save.cleanup",
}

local function open(source)
  return assert(titles[source])
end

local function compose(source, reason)
  if source == "login" and profile[reason] then
    return "hacker-elite:ui.load." .. profile[reason] .. ".body"
  end
  if session[reason] then
    return "hacker-elite:session.open." .. session[reason]
  end
  return "hacker-elite:gateway." .. assert(checkpoint[reason])
end

return {
  open = open,
  compose = compose,
  handle = function() return "" end,
}
