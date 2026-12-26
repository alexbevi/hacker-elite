-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.mission-deadline"

local function cases()
  host.test("canonical_assignment_id", target, "")
  host.test("expire_once", target, "")
  return nil
end

local function canonical_assignment_id()
  assert(host.accepts("1"))
  assert(host.accepts("4294967295"))
  for _, payload in ipairs({ "", "0", "01", "+1", "-1", "4294967296", "1.0", "1e0", " 1", "1\0" }) do
    assert(not host.accepts(payload), payload)
  end
  return nil
end

local function expire_once()
  host.expect_call("apply")
  host.dispatch("42", 100, 110)
  return nil
end

return { cases = cases, canonical_assignment_id = canonical_assignment_id, expire_once = expire_once }
