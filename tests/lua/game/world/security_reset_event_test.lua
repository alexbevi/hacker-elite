-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("sweep_and_reschedule", "hacker-elite:events.security-reset", "")
  host.test("sweep_legacy", "hacker-elite:world.security-reset-legacy-flow", "")
  return nil
end

local function sweep_and_reschedule()
  local deadline, successor = 100, 28900
  host.expect_string("select_security_reset", "world.security-reset")
  host.expect_call("complete_security_reset")
  host.stub_integer("event_deadline", "world.security-reset", successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 2)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

local function sweep_legacy()
  host.expect_call("prepare_security_reset")
  host.expect_call("complete_security_reset")
  host.run()
  return nil
end

return {cases = cases, sweep_and_reschedule = sweep_and_reschedule, sweep_legacy = sweep_legacy}
