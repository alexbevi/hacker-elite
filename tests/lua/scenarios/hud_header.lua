-- SPDX-License-Identifier: GPL-3.0-or-later
local function pause()
  local before = host.date()
  local date, location = host.caption("hud_date"), host.caption("hud_location")
  host.click("hud_speed 0", 200)
  assert(host.speed() == 0 and host.modal())
  host.observe(201, 86400, "192.0.2.10")
  assert(host.caption("hud_date") == date and host.caption("hud_location") == location)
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
  local date = host.caption("clock")
  host.click("hold", 100)
  assert(host.modal() and host.speed() == 0)
  host.observe(101, 86400, "192.0.2.10")
  assert(host.caption("clock") == date and host.caption("endpoint") == "192.0.2.10")
  host.click("msgbox_close", 102)
  assert(not host.modal() and host.speed() == 4)
  host.observe(103, 86400, "192.0.2.11")
  assert(host.caption("clock") ~= date and host.caption("endpoint") == "192.0.2.10")
  host.click("quiet", 104)
  assert(host.speed() == 0 and not host.modal())
  host.click("run", 105)
  assert(host.speed() == 4 and not host.modal())
  host.click("invalid", 106)
  assert(host.modal() and host.speed() == 4 and host.failed())
  assert(host.caption("msgbox_title") == "Unavailable")
  assert(host.message(106) == "Game time has stopped. Log off to save the current session.")
  host.click("msgbox_close", 107)
  host.click("hold", 108)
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
