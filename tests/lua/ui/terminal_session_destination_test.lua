-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("saved_report_obeys_recovery_eligibility", "hacker-elite:terminal-session-destination", "")
  return nil
end

local function saved_report_obeys_recovery_eligibility()
  assert(host.terminal_session_destination(true, false) == "recoverable-report")
  assert(host.terminal_session_destination(false, false) == "report")
  assert(host.terminal_session_destination(true, true) == "recoverable-report")
  assert(host.terminal_session_destination(false, true) == "report")
  return nil
end

return {cases = cases, saved_report_obeys_recovery_eligibility = saved_report_obeys_recovery_eligibility}
