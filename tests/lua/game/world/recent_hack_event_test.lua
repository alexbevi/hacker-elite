-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.recent-hack-check"

local function cases()
  host.test("payload", target, "")
  host.test("successor", target, "")
  return nil
end

local function payload()
  assert(host.accepts(""))
  assert(not host.accepts("unexpected"))
  return nil
end

local function successor()
  host.expect_count("recent_hack_day", 2)
  host.expect_count("recent_hack_count", 4)
  host.expect_integers("apply_recent_hack_rule", 2, 4)
  host.stub_index_integer("recent_hack_deadline", 100, 600)
  host.expect_integer("reschedule", 600)
  host.dispatch("", 100, 110)
  return nil
end

return { cases = cases, payload = payload, successor = successor }
