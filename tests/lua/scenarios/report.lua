-- SPDX-License-Identifier: GPL-3.0-or-later
local function fields()
  assert(host.caption("obituary_name") == "Agent Zoë O'Connor")
  assert(host.caption("obituary_text") == "Welcome to Uplink")
  assert(host.caption("obituary_finances") == "-2147483647 credits")
  assert(host.caption("obituary_urating") == "TERMINAL")
  assert(host.caption("obituary_nrating") == "Revolutionary")
  assert(host.caption("obituary_highsecurityhacks") == "You compromised 7 high security systems")
  assert(host.caption("obituary_systemsdestroyed") == "You destroyed 31 computers")
  assert(host.caption("obituary_livesruined") == "You ruined the lives of -2 people")
  assert(host.caption("obituary_score") == "Final Score    -123456")
end

local function awards()
  assert(host.caption("obituary_numberoutof") == "(16 out of 12)")
  for i = 0, 15 do
    assert(host.at("obituary_award " .. i, 30 + i * 18, 420))
  end
  assert(not host.exists("obituary_award 16"))
  assert(host.tip("obituary_award 0") == "Completed Special Mission 'Backfire'")
  assert(host.tip("obituary_award 15") == "Completed Special Mission '15'")
end

local function replace()
  host.reload(250)
  assert(host.screen() == "report" and not host.live())
  assert(not host.exists("obituary_mainmenu") and not host.exists("pi"))
  assert(host.at("balance", 320, 60) and host.caption("balance") == "-2147483647 credits")
  assert(host.caption("reason") == "Welcome to Uplink")
  host.click("balance", 300)
  assert(host.screen() == "login")
end

local function run(custom)
  assert(host.screen() == "report" and not host.live())
  fields()
  awards()
  if custom then replace() end
  return nil
end

return { run = run }
