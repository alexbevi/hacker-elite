-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("action", "hacker-elite:voice-analyser-window", "")
  host.test("input_order", "hacker-elite:voice-analyser-input-order", "")
  host.test("play_visibility", "hacker-elite:voice-analyser-play", "")
  return nil
end

local function action()
  local state = host.open()
  assert(host.handle(state, "play", false) == state and host.command() == "")
  assert(host.handle(state, "play", true) == state and host.command() == "play")
  assert(host.handle(state, "select", false) == state and host.command() == "select")
  assert(host.handle(state, "close", false) == state and host.command() == "close")
  assert(host.handle(state, "unknown", true) == state and host.command() == "")
  return nil
end

local function input_order()
  assert(host.layout("handle", "") == "close title play status waveform")
  return nil
end

local function play_visibility()
  assert(host.layout("handle", "ready") == "show")
  for _, phase in ipairs({"awaiting", "recording", "analysing", "playing", "download-start", "downloading", "stored"}) do
    assert(host.layout("handle", phase) == "hide")
  end
  return nil
end

return {cases = cases, action = action, input_order = input_order, play_visibility = play_visibility}
