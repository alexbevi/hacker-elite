-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("selection", "hacker-elite:decypher-selection", "")
  return nil
end

local function selection()
  assert(host.layout("handle", "") == "cancel-and-raise")
  return nil
end

return { cases = cases, selection = selection }
