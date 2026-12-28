-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("registry_order", "hacker-elite:tasks.faith-target", "")
  return nil
end

local function registry_order()
  assert(host.select(2.5, 0) == 0)
  assert(host.select(2.5, 1) == 1)
  assert(host.select(2.5, 3) == 1)
  return nil
end

return {cases = cases, registry_order = registry_order}
