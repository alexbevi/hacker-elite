-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("paging", "hacker-elite:personal-mail", "")
  return nil
end

local function paging()
  local state = host.open()
  local function turn(action, first, expected)
    assert(host.paged_input(state, action, true, true, first, 8, 13) == state)
    assert(host.command() == "line" and host.argument() == tostring(expected))
  end
  turn("page-down", 0, 8)
  turn("page-down", 8, 13)
  turn("page-up", 13, 5)
  turn("page-up", 5, 0)
  assert(host.paged_input(state, "page-up", true, true, 0, 8, 0) == "" and host.command() == "")
  assert(host.paged_input(state, "cancel 20", true, true, 0, 8, 13) == "" and host.command() == "")
  return nil
end

return { cases = cases, paging = paging }
