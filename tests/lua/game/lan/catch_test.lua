-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("consequences", "hacker-elite:world.lan-catch", "")
  return nil
end

local function consequences()
  host.expect_string("select_investigator", "missions.npc-dispatch")
  host.expect_call("assign_investigation")
  host.expect_string("queue_npc_attempt", "npc-attempt")
  host.expect_call("disconnect")
  host.run()
  return nil
end

return { cases = cases, consequences = consequences }
