-- SPDX-License-Identifier: GPL-3.0-or-later
local phone = "hacker-elite:remote.phone."
local pickup = "sounds/phonepickup.wav"

local function cases()
  local target = "hacker-elite:remote-phone"
  host.test("answered", target, "")
  host.test("unanswered", target, "")
  host.test("replacement", target, "ringback")
  return nil
end

local function rings(count, last)
  host.expect_cue("ringing", phone .. "blank", "", 1000)
  for i = 1, count do
    host.expect_cue(i == count and last or "ringing", phone .. "ringing", "sounds/ringout.wav", 2500)
  end
end

local function answered()
  local state = host.open()
  rings(2, "connecting")
  host.expect_cue("speaking", phone .. "connected", pickup, 1500)
  for _, sample in ipairs({0, 2, 1}) do
    host.expect_cue("speaking", "", "sounds/analyser/hello5_" .. sample .. ".wav", 2500)
  end
  host.expect_cue("hung-up", "", "sounds/analyser/hello5_0.wav", 2500)
  host.expect_cue("complete", phone .. "lost", pickup, 0)
  assert(host.schedule(state, "start", true, 5, 0, 1) == state)
  return nil
end

local function unanswered()
  local state = host.open()
  rings(8, "hung-up")
  host.expect_cue("complete", phone .. "unanswered", pickup, 0)
  assert(host.schedule(state, "start", false, 4, 2, 0) == state)
  return nil
end

local function replacement()
  local state = host.open()
  host.expect_cue("ringing", phone .. "blank", "", 100)
  host.expect_cue("hung-up", "", pickup, 400)
  host.expect_cue("complete", phone .. "unanswered", "sounds/close.wav", 0)
  assert(host.schedule(state, "start", false, 4, 2, 0) == state)
  return nil
end

return { cases = cases, answered = answered, unanswered = unanswered, replacement = replacement }
