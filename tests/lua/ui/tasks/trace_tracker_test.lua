-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("actions", "hacker-elite:trace-tracker-window", "")
  return nil
end

local function actions()
  local state = host.open()
  assert(host.transition(state, "display") == state and host.command() == "")
  assert(host.transition(state, "audio") == state and host.command() == "toggle-audio")
  assert(host.transition(state, "close") == state and host.command() == "close")
  return nil
end

return {cases = cases, actions = actions}
