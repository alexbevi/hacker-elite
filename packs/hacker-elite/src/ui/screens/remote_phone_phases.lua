-- SPDX-License-Identifier: GPL-3.0-or-later

local function follows(previous, phase, answered)
  if previous == "ringing" then
    return phase == "ringing" or phase == (answered and "connecting" or "hung-up")
  end
  if previous == "connecting" then return phase == "speaking" end
  if previous == "speaking" then return phase == "speaking" or phase == "hung-up" end
  return previous == "hung-up" and phase == "complete"
end

local function select(previous, phase, audible, delay, answered)
  if previous == "" then
    assert(phase == "ringing", "Phone must start with a ringing cue")
  else
    assert(audible and follows(previous, phase, answered) and ((phase == "complete") == (delay == 0)),
      "Invalid phone sequence")
  end
  if phase == "speaking" then return "speaking" end
  if phase == "hung-up" or phase == "complete" then return "hung-up" end
  return "other"
end

return { select = select }
