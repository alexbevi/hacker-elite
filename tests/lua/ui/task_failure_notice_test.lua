-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:task-failure-notice"
  host.test("deletion_diagnostic", target, "")
  host.test("general_diagnostic", target, "")
  return nil
end

local function deletion_diagnostic()
  host.expect_strings("notice", "hacker-elite:log-deleter.error.title", "hacker-elite:log-deleter.error.body")
  assert(host.step_text("handle", "log-deleter.presentation-preflight", "HE-12") == "notice")
  return nil
end

local function general_diagnostic()
  host.expect_strings("notice", "hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body")
  assert(host.step_text("handle", "log-deleter-other", "HE-13") == "notice")
  return nil
end

return {
  cases = cases,
  deletion_diagnostic = deletion_diagnostic,
  general_diagnostic = general_diagnostic,
}
