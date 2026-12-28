-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:events.npc-dispatch"
  host.test("dispatch_and_reschedule", target, "")
  host.test("complete_without_assignment", target, "")
  return nil
end

local function dispatch(assigned)
  local deadline, successor = 100, 28900
  host.stub_key_boolean("select_npc_dispatch", "missions.npc-dispatch", assigned)
  if assigned then host.expect_call("queue_npc_dispatch_attempt") end
  host.expect_call("complete_npc_dispatch")
  host.stub_integer("event_deadline", "missions.npc-dispatch", successor)
  host.expect_integer("reschedule", successor)
  host.dispatch("", deadline, deadline + 2)
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

return {
  cases = cases,
  dispatch_and_reschedule = function() return dispatch(true) end,
  complete_without_assignment = function() return dispatch(false) end,
}
