-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-userid"
  host.test("inputs", target, "")
  host.test("replacement", target, "signin")
  return nil
end

local function request(state, action, running, name, argument)
  assert(host.handle(state, action, running) == state)
  assert(host.command() == name and host.argument() == argument)
end

local function inputs()
  local state = host.open()
  request(state, "submit", true, "submit", "")
  request(state, "return", true, "submit", "")
  request(state, "keypad-enter", false, "submit", "")
  request(state, "target", true, "target", "")
  request(state, "useridscreen_code 2", false, "prefill", "useridscreen_code 2")
  for _, action in ipairs({"escape", "files", "Proceed", "useridscreen_code"}) do
    assert(host.handle(state, action, true) == "" and host.command() == "")
  end
  return nil
end

local function replacement()
  local state = host.open()
  request(state, "recall", false, "prefill", "saved")
  request(state, "enter", true, "submit", "")
  assert(host.handle(state, "submit", true) == "" and host.command() == "")
  return nil
end

return { cases = cases, inputs = inputs, replacement = replacement }
