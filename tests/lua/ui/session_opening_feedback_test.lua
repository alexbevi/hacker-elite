-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  for _, name in ipairs({"phases", "storage", "script"}) do
    host.test(name, "hacker-elite:session-opening-feedback", "")
  end
  return nil
end

local function phases()
  for phase, reason in pairs({storage = "no_storage", resources = "read_resources", content = "prepare_content",
                              desktop = "prepare_desktop", boot = "prepare_boot", session = "session_failed"}) do
    assert(host.opening_feedback("login", phase, "", "", "", false) == reason, phase)
  end
  assert(host.opening_feedback("login", "destination", "", "", "", false) == "destination_failed")
  assert(host.opening_feedback("gateway", "destination", "", "", "", false) == "session_failed")
  return nil
end

local function storage()
  for _, code in ipairs({"record", "checkpoint", "conflicting-generations", "stale-generation", "aliased", "not-regular"}) do
    assert(host.opening_feedback("login", "session", code, "", "", false) == "session_changed", code)
  end
  assert(host.opening_feedback("login", "session", "record", "unsupported-provider-state", "", false) == "session_state")
  assert(host.opening_feedback("login", "session", "record", "unsupported-provider-state", "", true) == "cleanup_failed")
  assert(host.opening_feedback("gateway", "boot", "io", "", "", false) == "prepare_boot")
  return nil
end

local function script()
  for _, code in ipairs({"instruction-limit", "heap-limit", "host-call-limit"}) do
    assert(host.opening_feedback("gateway", "content", "", "", code, false) == "content_limit", code)
  end
  assert(host.opening_feedback("gateway", "content", "", "", "runtime", false) == "prepare_content")
  assert(host.opening_feedback("gateway", "desktop", "", "", "cancelled", false) == "prepare_desktop")
  return nil
end

return { cases = cases, phases = phases, storage = storage, script = script }
