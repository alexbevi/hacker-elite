-- SPDX-License-Identifier: GPL-3.0-or-later
local function pause()
  local before = host.date()
  host.click("hud_speed 0", 200)
  assert(host.speed() == 0 and host.modal())
  host.update(999999)
  assert(host.date() == before)
  host.enter(1000000)
  assert(host.speed() == 0 and host.modal())
  host.activate("hud_speed 3")
  assert(host.speed() == 0)
  host.click("msgbox_title", 1000001)
  assert(host.speed() == 1 and not host.modal())
  host.click("hud_speed 0", 1000002)
  host.click("msgbox_close", 1000003)
  assert(host.speed() == 1 and not host.modal())
  host.click("hud_topleftclick", 1000004)
  assert(host.logoff() and not host.logoff())
  host.click("hud_mainmenu", 1000005)
  assert(host.logoff())
  return nil
end

local function replacement()
  assert(not host.exists("hud_mainmenu") and not host.exists("hud_speed 0"))
  assert(host.at("endpoint", 300, 40, 100, 18))
  assert(host.caption("endpoint") == "127.0.0.1")
  host.click("hold", 100)
  assert(host.modal() and host.speed() == 0)
  host.click("msgbox_close", 101)
  assert(not host.modal() and host.speed() == 4)
  host.click("invalid", 102)
  assert(host.modal() and host.speed() == 4 and host.failed())
  host.click("msgbox_close", 103)
  host.click("hold", 104)
  assert(not host.modal() and host.speed() == 4)
  return nil
end

local function restored(restarted, saved_date)
  assert(host.modal() and host.caption("msgbox_title") == "Message")
  if restarted then
    host.update(20000)
    assert(host.message() == "Uplink is paused\nClick Close to continue")
    assert(host.date() == saved_date and not host.animating())
    host.click("msgbox_close", 20000)
  else
    host.click("msgbox_close", 999)
  end
  assert(host.speed() == 1 and not host.modal())
  return nil
end

return { pause = pause, replacement = replacement, restored = restored }
