-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("paging", "hacker-elite:stock-market", "")
  host.test("trading", "hacker-elite:stock-market", "")
  return nil
end

local function expect(detail, offset, count, trading, action, command, argument)
  local state = host.open()
  local result = host.list_input(state, action, detail, offset, count, trading)
  assert(result == (command and state or ""))
  assert(host.command() == (command or "") and host.argument() == (argument or ""))
end

local function paging()
  expect(false, 0, 14, false, "next")
  expect(false, 0, 15, false, "next", "page", "14")
  expect(false, 14, 15, false, "prev", "page", "0")
  expect(false, 14, 15, false, "0", "inspect", "14")
  expect(false, 14, 15, false, "1")
  expect(false, 0, 15, true, "14")
  expect(false, 0, 0, false, "0")
  expect(false, 14, 15, false, "apply_filter", "filter", "0")
  expect(false, 0, 0, false, "back", "menu")
  expect(true, 14, 1, false, "back", "list")
  return nil
end

local function trading()
  for _, action in ipairs({"buy", "sell"}) do
    expect(false, 0, 1, true, action)
    expect(true, 0, 1, false, action)
    expect(true, 0, 1, true, action, action)
  end
  expect(true, 0, 1, true, "0")
  expect(true, 0, 1, true, "apply_filter")
  return nil
end

return { cases = cases, paging = paging, trading = trading }
