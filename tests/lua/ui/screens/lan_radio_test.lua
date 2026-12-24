-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("signal", "hacker-elite:lan-radio", "")
  return nil
end

local function signal()
  local state = host.open()
  local function expect(action, running, waits, command, argument)
    assert(host.input(state, action, running, 1600, waits) == state)
    assert(host.command() == command and host.argument() == argument)
  end

  assert(host.input(state, "return", false, 1600, 0) == "" and host.command() == "")
  expect("return", true, 0, "after", "700")
  expect("test", false, 1, "after", "200")
  expect("timer", false, 7, "after", "500")
  expect("test", true, 12, "after", "250")
  expect("timer", false, 13, "reply", "")
  expect("test", false, 13, "reply", "")
  return nil
end

return {cases = cases, signal = signal}
