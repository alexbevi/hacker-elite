-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("waiting_phases", "hacker-elite:tasks.file-copier-reselect", "")
  return nil
end

local function waiting_phases()
  assert(host.pickup(0, "none"))
  assert(host.pickup(0, "clear-source"))
  assert(not host.pickup(1, "none"))
  assert(host.pickup(2, "none"))
  assert(not host.pickup(3, "none"))
  return nil
end

return { cases = cases, waiting_phases = waiting_phases }
