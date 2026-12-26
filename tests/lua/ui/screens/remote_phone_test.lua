-- SPDX-License-Identifier: GPL-3.0-or-later
local pickup = "sounds/phonepickup.wav"

local function cases()
  local target = "hacker-elite:remote-phone"
  host.test("answered", target, "")
  host.test("unanswered", target, "")
  host.test("replacement", target, "ringback")
  return nil
end

local function rings(count, last)
  local text = " "
  host.expect_cue("ringing", text, "", 1000)
  for i = 1, count do
    text = text .. "\nRinging..."
    host.expect_cue(i == count and last or "ringing", text, "sounds/ringout.wav", 2500)
  end
  return text
end

local function answered()
  local state = host.open()
  local text = rings(2, "connecting") .. "\n\nConnected\nVoice channel open\n"
  host.expect_cue("speaking", text, pickup, 1500)
  for _, sample in ipairs({0, 2, 1}) do
    host.expect_cue("speaking", text, "sounds/analyser/hello5_" .. sample .. ".wav", 2500)
  end
  host.expect_cue("hung-up", text, "sounds/analyser/hello5_0.wav", 2500)
  host.expect_cue("complete", text .. "\n\nConnection lost\n(Receiver hung up)", pickup, 0)
  assert(host.schedule(state, "start", true, 5, 0, 1) == state)
  return nil
end

local function unanswered()
  local state = host.open()
  local text = rings(8, "hung-up")
  host.expect_cue("complete", text .. "\n\nNo answer", pickup, 0)
  assert(host.schedule(state, "start", false, 4, 2, 0) == state)
  return nil
end

local function replacement()
  local state = host.open()
  host.expect_cue("ringing", " ", "", 100)
  host.expect_cue("hung-up", "", pickup, 400)
  host.expect_cue("complete", "\n\nNo answer", "sounds/close.wav", 0)
  assert(host.schedule(state, "start", false, 4, 2, 0) == state)
  return nil
end

return { cases = cases, answered = answered, unanswered = unanswered, replacement = replacement }
