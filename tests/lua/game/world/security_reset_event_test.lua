-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("sweep_and_reschedule", "hacker-elite:events.security-reset", "")
  return nil
end

local function sweep_and_reschedule()
  local deadline, successor = 100, 28900
  host.expect_call("prepare_security_reset")
  host.expect_call("complete_security_reset")
  host.stub_index_integer("security_reset_deadline", deadline, successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 2)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, sweep_and_reschedule = sweep_and_reschedule }
