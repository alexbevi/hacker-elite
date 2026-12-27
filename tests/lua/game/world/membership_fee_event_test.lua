-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("collect_and_reschedule", "hacker-elite:events.membership-fee", "")
  return nil
end

local function collect_and_reschedule()
  local deadline, successor = 3661, 2595661
  host.expect_call("collect_membership_fee")
  host.stub_index_integer("membership_fee_deadline", deadline, successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 10)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, collect_and_reschedule = collect_and_reschedule }
