-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("dismiss", "hacker-elite:service-topic", "")
  return nil
end

local function dismiss()
  local state = host.open()
  for _, running in ipairs({false, true}) do
    assert(host.handle(state, "back", running) == state)
    assert(host.command() == "menu" and host.argument() == "")
    assert(host.handle(state, "topic", running) == "" and host.command() == "")
  end
  assert(host.handle(state, "return", false) == "" and host.command() == "")
  assert(host.handle(state, "return", true) == state)
  assert(host.command() == "menu" and host.argument() == "")
  return nil
end

return { cases = cases, dismiss = dismiss }
