-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(notifications_first, recovery)
  local diagnostic = host.diagnostic()
  if recovery then
    assert(host.contains(diagnostic, "Invalid Desktop sound order"), diagnostic)
  else
    assert(diagnostic == "", diagnostic)
  end
  host.mouse("hud_sendmail", false)
  assert(host.exists("sendmail_body box"))
  host.mouse("hud_sendmail", false)
  assert(not host.exists("sendmail_body box") and host.diagnostic() == "")

  local arrivals = "sounds/newmail.wav\nsounds/newmail.wav"
  local close = "sounds/close.wav"
  local expected = notifications_first and (arrivals .. "\n" .. close) or (close .. "\n" .. arrivals)
  local cues = host.take_dialog_cues()
  assert(cues == expected, "Unexpected cue order: " .. cues)
  assert(host.take_dialog_cues() == "", "A drained cue played twice")
  return nil
end

return {run = run}
