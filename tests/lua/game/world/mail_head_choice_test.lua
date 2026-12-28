-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.mail-head-choice"
  host.test("pending_predecessor", target, "")
  host.test("finished_predecessor", target, "")
  return nil
end

local function pending_predecessor()
  assert(host.prefer_inbox("employer@example.net", true))
  return nil
end

local function finished_predecessor()
  assert(not host.prefer_inbox("employer@example.net", false))
  return nil
end

return {
  cases = cases,
  pending_predecessor = pending_predecessor,
  finished_predecessor = finished_predecessor,
}
