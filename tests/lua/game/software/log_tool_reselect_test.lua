-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("after_work", "hacker-elite:tasks.log-tool-reselect", "")
  host.test("eligible_work", "hacker-elite:tasks.log-tool-reselect", "")
  host.test("replacement", "hacker-elite:tasks.log-tool-reselect", "log-tool-reselection")
  return nil
end

local function after_work()
  assert(host.pickup(false, false, false))
  assert(not host.pickup(true, false, false))
  assert(host.pickup(true, true, false))
  assert(host.pickup(true, false, true))
  return nil
end

local function eligible_work()
  assert(host.select_pickup(false, false, false, false, true))
  assert(not host.select_pickup(true, false, false, false, true))
  assert(host.select_pickup(true, true, false, false, true))
  assert(host.select_pickup(true, false, true, false, true))
  assert(not host.select_pickup(true, true, false, false, false))
  assert(not host.select_pickup(false, false, false, true, true))
  return nil
end

local function replacement()
  assert(not host.pickup(true, true, false))
  assert(not host.pickup(true, false, true))
  return nil
end

return { cases = cases, after_work = after_work, eligible_work = eligible_work, replacement = replacement }
