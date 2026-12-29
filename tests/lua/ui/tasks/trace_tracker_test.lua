-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("actions", "hacker-elite:trace-tracker-window", "")
  return nil
end

local function actions()
  local state = host.open()
  assert(host.handle(state, "display", true) == state and host.command() == "")
  assert(host.handle(state, "audio", true) == state)
  assert(host.command() == "set-audio" and host.argument() == "off")
  assert(host.handle(state, "audio", false) == state)
  assert(host.command() == "set-audio" and host.argument() == "on")
  assert(host.handle(state, "close", false) == state and host.command() == "close")
  return nil
end

return {cases = cases, actions = actions}
