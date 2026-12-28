-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:missions.npc-dispatch-flow"
  host.test("without_assignment", target, "")
  host.test("with_assignment", target, "")
  return nil
end

local function check_dispatch(assigned)
  host.stub_boolean("choose_mission", assigned)
  host.expect_call("prepare_investigator")
  if assigned then
    host.expect_call("queue_attempt")
  end
  return host.run()
end

return {
  cases = cases,
  without_assignment = function() return check_dispatch(false) end,
  with_assignment = function() return check_dispatch(true) end,
}
