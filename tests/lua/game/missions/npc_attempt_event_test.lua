-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.npc-attempt"

local function cases()
  host.test("named_payload", target, "")
  host.test("consume_head", target, "")
  host.test("retain_head", target, "")
  return nil
end

local function named_payload()
  assert(host.accepts("Saved investigator é"))
  assert(host.accepts(string.rep("a", 127)))
  assert(not host.accepts(""))
  assert(not host.accepts(string.rep("a", 128)))
  assert(not host.accepts(string.char(255)))
  assert(not host.accepts("Saved\0investigator"))
  return nil
end

local function complete_attempt(consume)
  local investigator = "Saved investigator é"
  host.expect_strings_flag_result("select_npc_attempt_rules", "missions.npc-attempt", "missions.npc-attempt-queue", consume)
  host.expect_flag("complete_npc_attempt", consume)
  host.dispatch(investigator, 100, 110)
  return nil
end

return {
  cases = cases,
  named_payload = named_payload,
  consume_head = function() return complete_attempt(true) end,
  retain_head = function() return complete_attempt(false) end,
}
