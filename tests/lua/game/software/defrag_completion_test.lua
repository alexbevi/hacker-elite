-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("work_boundary", "hacker-elite:files.defrag-completion", "")
  return nil
end

local function work_boundary()
  assert(host.finished(0, 0))
  assert(not host.finished(0, 27))
  assert(not host.finished(26, 27))
  assert(host.finished(27, 27))
  return nil
end

return { cases = cases, work_boundary = work_boundary }
