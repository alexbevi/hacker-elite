-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.recent-hacks"

local function cases()
  for _, name in ipairs({"weekly_deadline", "rollover", "signed_decay", "wrapped_decay"}) do
    host.test(name, target, "")
  end
  return nil
end

local function weekly_deadline()
  local saved = 45 * 86400 + 3661
  assert(host.next_deadline(saved, 1970, 2, 16, false) == saved + 7 * 86400)
  return nil
end

local function rollover()
  host.expect_three_integers("counters", 31, 0, 12)
  host.update(1, 31, 12, 44)
  return nil
end

local function signed_decay()
  host.expect_three_integers("counters", 41, 3, 0)
  host.update(9, 40, 3, -7)
  return nil
end

local function wrapped_decay()
  host.expect_three_integers("counters", 0, 10, 0)
  host.update(9, 2147483647, 10, -8)
  return nil
end

return {
  cases = cases,
  weekly_deadline = weekly_deadline,
  rollover = rollover,
  signed_decay = signed_decay,
  wrapped_decay = wrapped_decay,
}
