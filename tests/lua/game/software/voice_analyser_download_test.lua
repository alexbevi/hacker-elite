-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("boundaries", "hacker-elite:voice.analyser-download", "")
  host.test("source_transitions", "hacker-elite:voice.analyser-download-source", "")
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

local function source_transitions()
  assert(host.choose("download-start", "unbound", false, false) == "hold")
  assert(host.choose("download-start", "gateway", false, false) == "begin")
  assert(host.choose("download-start", "remote", false, false) == "begin")
  assert(host.choose("downloading", "gateway", false, true) == "transfer")
  assert(host.choose("downloading", "gateway", true, false) == "retire")
  assert(host.choose("downloading", "remote", true, true) == "transfer")
  assert(host.choose("downloading", "remote", false, true) == "retire")
  assert(host.choose("downloading", "remote", true, false) == "retire")
  return nil
end

return {cases = cases, boundaries = boundaries, source_transitions = source_transitions}
