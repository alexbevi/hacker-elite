-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("dispatch_and_reschedule", "hacker-elite:events.npc-dispatch", "")
  return nil
end

local function dispatch_and_reschedule()
  local deadline, successor = 100, 28900
  host.expect_call("dispatch_npc_mission")
  host.stub_index_integer("npc_dispatch_deadline", deadline, successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 2)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return { cases = cases, dispatch_and_reschedule = dispatch_and_reschedule }
