-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(completed_missions, lan_alarm)
  for _ = 1, completed_missions do
    host.play("success.wav", 25)
  end
  if lan_alarm then host.play("siren.wav", 25) end
  return ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
