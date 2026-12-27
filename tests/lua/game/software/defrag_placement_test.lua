-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("scanned_space", "hacker-elite:files.defrag-placement", "")
  return nil
end

local function scanned_space()
  assert(not host.place(2, 0))
  assert(not host.place(2, 1))
  assert(host.place(2, 2))
  assert(host.place(2, 3))
  return nil
end

return { cases = cases, scanned_space = scanned_space }
