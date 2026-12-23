-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:remote-voice"
  host.test("access", target, "")
  host.test("replacement", target, "waveform")
  return nil
end

local function access()
  local state = host.open()
  for _, phase in ipairs({"awaiting", "playing", "denied"}) do
    assert(host.resolve(state, "access", true, phase) == "" and host.command() == "")
  end
  for _, action in ipairs({"return", "enter", "grant", "play", "escape"}) do
    assert(host.resolve(state, action, true, "granted") == "" and host.command() == "")
  end
  assert(host.resolve(state, "access", false, "granted") == state)
  assert(host.command() == "access" and host.argument() == "")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.resolve(state, "access", true, "granted") == "" and host.command() == "")
  assert(host.resolve(state, "continue", true, "playing") == state)
  assert(host.command() == "access" and host.argument() == "")
  return nil
end

return { cases = cases, access = access, replacement = replacement }
