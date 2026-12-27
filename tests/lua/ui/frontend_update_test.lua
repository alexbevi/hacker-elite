-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("order", "hacker-elite:frontend-update", "")
  return nil
end

local function order()
  local expected = "startup clock screen music autosave preferences"
  assert(host.frontend_plan("login") == expected)
  assert(host.frontend_plan("desktop") == expected)
  return nil
end

return { cases = cases, order = order }
