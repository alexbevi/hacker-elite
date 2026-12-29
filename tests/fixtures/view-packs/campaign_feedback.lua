-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(event)
  if event == "revelation-release" then
    host.play("revelation.wav", 60)
  else
    host.play(event == "faith-purged" and "close.wav" or "faith.wav", 50)
    if event == "faith-absent" then
      host.notice("campaign-feedback:title", "campaign-feedback:absent")
    elseif event == "faith-purged" then
      host.notice("campaign-feedback:title", "campaign-feedback:purged")
    else
      assert(event == "faith-waiting")
    end
  end
  return event
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
