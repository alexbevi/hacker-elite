-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:missions.fine-expiry"

local function cases()
  for _, name in ipairs({"strict_boundary", "adjacent_expiry", "cadence"}) do
    host.test(name, target, "")
  end
  return nil
end

local function strict_boundary()
  host.stub_count("mission_count", 3)
  host.stub_index_integer("mission_type", 0, 20)
  host.stub_index_integer("mission_type", 1, 20)
  host.stub_index_integer("mission_type", 2, 7)
  host.stub_index_integer("due", 0, 500)
  host.stub_index_integer("due", 1, 501)
  host.check(500)
  return nil
end

local function adjacent_expiry()
  host.stub_index_integer("mission_type", 0, 20)
  host.stub_index_integer("due", 0, 500)
  host.stub_index_integer("mission_type", 1, 20)
  host.stub_index_integer("due", 1, 500)
  host.expect_count("mission_count", 2)
  host.expect_integer("fail", 0)
  host.expect_integer("fail", 1)
  host.check(501)
  return nil
end

local function cadence()
  assert(host.initialize(500, true) == 500)
  assert(host.initialize(500, false) == 86900)
  assert(host.next_deadline(500, true) == 500)
  assert(host.next_deadline(500, false) == 86900)
  return nil
end

return {
  cases = cases,
  strict_boundary = strict_boundary,
  adjacent_expiry = adjacent_expiry,
  cadence = cadence,
}
