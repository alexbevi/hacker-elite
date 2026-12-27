-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("expire_and_reschedule", "hacker-elite:events.mission-due-check", "")
  return nil
end

local function expire_and_reschedule()
  local deadline, successor = 100, 86500
  host.expect_call("expire_due_fines")
  host.stub_index_integer("fine_expiry_deadline", deadline, successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 2)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, expire_and_reschedule = expire_and_reschedule }
