-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("offered_files", "hacker-elite:tasks.file-deleter-target", "")
  host.test("busy_and_empty", "hacker-elite:tasks.file-deleter-target", "")
  return nil
end

local function offered_files()
  assert(host.accept("target", 0, false))
  assert(host.accept("target", 6, true))
  assert(host.accept("target", 65536, false))
  return nil
end

local function busy_and_empty()
  assert(not host.accept("target", -1, false))
  assert(not host.accept("target", -1, true))
  assert(not host.accept("deleting", 6, false))
  assert(not host.accept("finished", 6, true))
  return nil
end

return { cases = cases, offered_files = offered_files, busy_and_empty = busy_and_empty }
