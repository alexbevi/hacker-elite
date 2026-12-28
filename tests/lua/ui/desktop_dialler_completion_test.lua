-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-dialler-completion"
  host.test("completion_gate", target, "")
  host.test("failure_while_paused", target, "")
  return nil
end

local function completion_gate()
  assert(host.dialler_completion("ready", true, true) == "complete")
  assert(host.dialler_completion("ready", false, false) == "wait")
  return nil
end

local function failure_while_paused()
  assert(host.dialler_completion("failed", false, true) == "report-error")
  return nil
end

return {cases = cases, completion_gate = completion_gate, failure_while_paused = failure_while_paused}
