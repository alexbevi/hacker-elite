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
  host.stub_integer("select_recent_hack_updates", "world.recent-hacks", 2)
  host.expect_call("apply_recent_hack_update")
  host.expect_call("apply_recent_hack_update")
  host.stub_integer("event_deadline", "world.recent-hacks", 600)
  host.expect_integer("reschedule", 600)
  host.dispatch("", 100, 110)
  return nil
end

return { cases = cases, payload = payload, successor = successor }
