-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.npc-attempt"

local function cases()
  host.test("named_payload", target, "")
  host.test("attempt_once", target, "")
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

local function attempt_once()
  host.expect_string("attempt_npc_mission", "Saved investigator é")
  host.dispatch("Saved investigator é", 100, 110)
  return nil
end

return { cases = cases, named_payload = named_payload, attempt_once = attempt_once }
