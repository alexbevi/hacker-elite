-- SPDX-License-Identifier: GPL-3.0-or-later
local login = "okbutton 0 0 127.0.0.1"
local fast = "hud_speed 2"

local function cases()
  host.scenario("reload", "en", "", "", "compact-header", 12345, false)
  return nil
end

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function reload_manifest(name)
  host.manifest(name)
  host.key("Shift+F5", false)
end

local function run()
  click(fast)
  assert(host.fact("speed") == 2)
  local state, page = host.record(), host.control(login)
  local date, location = host.caption("hud_date"), host.caption("hud_location")
  local old = host.control(fast)

  host.mouse(login, true)
  reload_manifest("replacement")
  assert(host.control(fast) == old and host.control(login) == page)
  host.mouse("hud_location", false)

  host.mouse(fast, true)
  reload_manifest("replacement")
  assert(host.diagnostic() == "" and not host.exists(fast))
  assert(host.bounds("hold", "x") == 297 and host.bounds("endpoint", "y") == 40)
  assert(host.caption("clock") == date and host.caption("endpoint") == location)
  host.mouse("hold", false)
  host.activate_retired(old)
  assert(not host.modal() and host.record() == state and host.control(login) == page)

  local hold = host.control("hold")
  reload_manifest("invalid")
  assert(host.modal() and host.contains(host.diagnostic(), "Duplicate HUD refresh policy for speed"))
  assert(host.control("hold") == hold and not host.exists("partial"))
  assert(host.record() == state and host.control(login) == page)
  host.dismiss()

  click("hold")
  assert(host.modal() and host.fact("speed") == 0)
  reload_manifest("original")
  assert(host.control("hold") == hold and host.modal())
  click("msgbox_close")
  assert(host.fact("speed") == 4 and not host.modal())

  reload_manifest("original")
  assert(host.exists(fast) and not host.exists("hold"))
  assert(host.fact("speed") == 4 and host.control(login) == page)
  click(fast)
  assert(host.fact("speed") == 2)
  return nil
end

return {cases = cases, run = run}
