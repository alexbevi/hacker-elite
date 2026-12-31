-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("boundaries", "hacker-elite:voice.analyser-download", "")
  return nil
end

local function boundaries()
  host.fresh_invocations()
  host.extended_arithmetic()
  assert(not host.update(3, 0, 0))
  host.expect_integer("report_percentage", 33)
  assert(not host.update(3, 1, 1))
  assert(host.update(3, 3, 1))
  assert(not host.update(0, 0, 0))
  host.expect_integer("report_percentage", -2147483648)
  assert(not host.update(0, 0, 1))
  assert(host.update(0, 1, 1))
  return nil
end

return { cases = cases, boundaries = boundaries }
