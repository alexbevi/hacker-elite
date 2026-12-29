-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.mail-claim-capture"
  host.test("capture_in_mission_order", target, "")
  return nil
end

local function capture_in_mission_order()
  local mission_limit = 256
  for index = 1, mission_limit do
    host.expect_integer("capture", index)
  end
  return host.select("inbox", mission_limit)
end

return { cases = cases, capture_in_mission_order = capture_in_mission_order }
