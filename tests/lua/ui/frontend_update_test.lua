-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("order", "hacker-elite:frontend-update", "")
  return nil
end

local function order()
  local expected = "startup opening-clock session-clock screen music autosave preferences caret"
  assert(host.frontend_plan("login", "login") == expected)
  assert(host.frontend_plan("desktop", "") == expected)
  assert(host.frontend_plan("menu", "welcome") == expected)
  assert(host.frontend_plan("menu", "notice") == expected)
  return nil
end

return { cases = cases, order = order }
