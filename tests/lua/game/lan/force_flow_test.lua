-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("partial", "hacker-elite:tasks.lan-force-flow", "")
  host.test("completion", "hacker-elite:tasks.lan-force-flow", "")
  return nil
end

local function partial()
  assert(host.choose(100, 99, 1.0, true, true) == "continue")
  return nil
end

local function completion()
  host.stub_boolean("succeeds", false)
  assert(host.choose(100, 100, 1.0, true, true) == "failed")
  host.stub_boolean("succeeds", true)
  assert(host.choose(100, 100, 1.0, false, true) == "succeeded-alert")
  host.stub_boolean("succeeds", true)
  assert(host.choose(100, 100, 1.0, true, false) == "succeeded")
  return nil
end

return { cases = cases, partial = partial, completion = completion }
