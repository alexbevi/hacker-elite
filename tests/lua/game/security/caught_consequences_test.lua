-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:missions.npc-trace-consequences"
  host.test("admitted", target, "")
  host.test("declined", target, "")
  host.test("active", "hacker-elite:world.active-trace-consequences", "")
  host.test("claim_admitted", "hacker-elite:missions.player-trace-consequences", "")
  host.test("claim_declined", "hacker-elite:missions.player-trace-consequences", "")
  return nil
end

local function admitted()
  host.stub_boolean("caught_allowed", true)
  host.expect_call("apply_prefix")
  host.expect_call("apply_connection")
  host.expect_call("apply_response")
  host.expect_string("select_caught_legal", "world.caught-legal")
  return host.run()
end

local function declined()
  host.stub_boolean("caught_allowed", false)
  return host.run()
end

return {
  cases = cases,
  admitted = admitted,
  declined = declined,
  active = admitted,
  claim_admitted = admitted,
  claim_declined = declined,
}
