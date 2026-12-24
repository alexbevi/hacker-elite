-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:profile-feedback"
  host.test("profile", target, "")
  host.test("session", target, "")
  host.test("gateway", target, "")
  host.test("replacement", target, "lobby")
  return nil
end

local function profile()
  assert(host.open_with("login") == "hacker-elite:ui.load.title")
  local function check(reason, key)
    assert(host.observe("login", reason) == "hacker-elite:ui.load." .. key .. ".body", reason)
  end
  check("unavailable", "unavailable")
  check("invalid_name", "invalid-name")
  check("io_error", "read-failed")
  check("not_regular", "read-failed")
  check("unsupported_format", "unsupported")
  check("unsupported_version", "version")
  check("legacy_profile", "legacy-import")
  check("unsupported_state", "state-unavailable")
  check("destination_failed", "destination-failed")
  for _, reason in ipairs({
    "encoded_size_limit", "invalid_compression", "invalid_size", "checksum_mismatch",
    "invalid_fields", "name_mismatch", "completion_mismatch",
  }) do
    check(reason, "corrupt")
  end
  return nil
end

local function session()
  for _, source in ipairs({"login", "gateway"}) do
    local function check(reason, key)
      assert(host.observe(source, reason) == "hacker-elite:session.open." .. key, reason)
    end
    check("session_failed", "failed")
    check("session_changed", "changed")
    check("session_state", "state-unavailable")
    check("no_storage", "unavailable")
    check("read_resources", "resources")
    check("prepare_content", "content")
    check("content_limit", "content-limit")
    check("prepare_desktop", "desktop-failed")
    check("prepare_boot", "boot-failed")
    assert(host.observe(source, "cleanup_failed") == "hacker-elite:gateway.save.cleanup")
  end
  return nil
end

local function gateway()
  assert(host.open_with("gateway") == "hacker-elite:ui.action.failed.title")
  assert(host.observe("gateway", "gateway_failed") == "hacker-elite:gateway.completion.failed")
  assert(host.observe("gateway", "gateway_mismatch") == "hacker-elite:gateway.completion.mismatch")
  return nil
end

local function replacement()
  assert(host.open_with("login") == "hacker-elite:login.new-user.label")
  assert(host.observe("login", "unsupported_format") == "hacker-elite:login.proceed.label")
  return nil
end

return {cases = cases, profile = profile, session = session, gateway = gateway, replacement = replacement}
