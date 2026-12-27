-- SPDX-License-Identifier: GPL-3.0-or-later
local function click(id)
  host.mouse(id, false)
end

local function entry()
  local remote = host.control("linksscreen_link 0")
  local header = host.control("hud_date")
  local outside = host.rgb(20, 200)
  click("hud_hardware")
  assert(host.control("linksscreen_link 0") == remote and host.control("hud_date") == header)
  assert(host.caption("hw_title") == "GATEWAY" and host.caption("hw_cpu") == "")
  assert(host.bounds("hw_cpu", "x") == 728 and host.bounds("hw_cpu", "y") == 257)
  assert(host.bounds("hw_hardwaretitle", "x") == 768 and host.bounds("hw_hardware", "h") == 240)
  assert(host.bounds("hw_showgateway", "y") == 649)
  local devices = "DEVICES\nDevice B\nDevice A\n"
  host.tick(999)
  assert(host.caption("hw_hardware") ~= devices)
  host.tick(1)
  assert(host.caption("hw_hardware") == devices)
  local total = "Total CPU speed: 30 Ghz"
  host.tick(#total * 50 - 1001)
  assert(host.caption("hw_cpu") ~= total)
  host.tick(1)
  assert(host.caption("hw_cpu") == total)
  host.tick(5000 - #total * 50)
  assert(host.caption("hw_modem") == "Bandwidth: 7 Gq/s")
  assert(host.caption("hw_memory") == "Memory Capacity: 24 Gq")
  assert(host.caption("hw_hudupgrades") == "Custom feature\nOther\n")
  assert(host.rgb(20, 200) == outside)
  assert(host.rgb(host.bounds("hw_showgateway", "x") + 2, 651) == 0x0000ff)
  local old = host.control("hw_title")
  click("hw_showgateway")
  assert(host.exists("gateway_background") and not host.exists("hw_title"))
  assert(not host.exists("worldmap_smallmap") and not host.modal())
  host.expect_close(25)
  click("gateway_close")
  assert(not host.exists("gateway_background") and host.exists("worldmap_smallmap"))
  host.expect_close(25)
  click("hud_hardware")
  host.activate_retired(old)
  host.tick(0)
  assert(host.exists("hw_title") and host.silent())
  return nil
end

local function modal()
  click("hw_title")
  assert(host.exists("hw_title") and host.silent())
  click("msgbox_title")
  click("hw_title")
  assert(not host.exists("hw_title"))
  host.expect_close(25)
  return nil
end

local function reopen()
  click("hud_hardware")
  host.tick(6000)
  assert(host.caption("hw_cpu") == "Total CPU speed: 55 Ghz")
  assert(host.caption("hw_modem") == "Bandwidth: 3 Gq/s")
  assert(host.caption("hw_hardware") == "DEVICES\nNone")
  assert(host.caption("hw_hudupgrades") == "None\n")
  return nil
end

local function transitions()
  host.tick(1000)
  assert(host.caption("hw_cpu") == "Total CPU speed: 55 Ghz")
  click("hud_finance")
  assert(not host.exists("hw_title") and host.exists("finance_title"))
  click("hud_hardware")
  assert(not host.exists("finance_title") and host.exists("hw_title"))
  host.tick(5000)
  assert(host.caption("hw_cpu") == "Total CPU speed: 99 Ghz")
  click("worldmap_smallmap")
  assert(host.exists("worldmap_largemap") and not host.exists("hw_title") and not host.exists("localint_background"))
  click("hud_hardware")
  assert(host.exists("worldmap_largemap") and host.exists("hw_title"))
  click("hud_hardware")
  assert(not host.exists("hw_title") and host.diagnostic() == "")
  return nil
end

local function replacement()
  assert(not host.exists("hw_title") and host.caption("raw_modem") == "Bandwidth: 50 Gq/s")
  click("keep")
  assert(host.exists("leave") and host.silent())
  click("leave")
  assert(not host.exists("keep"))
  host.expect_close(40)
  click("hud_hardware")
  click("raw_modem")
  assert(host.exists("gateway_background") and not host.exists("keep"))
  host.expect_close(40)
  return nil
end

local function reload()
  local pack, show = "hardware-reload", "hw_showgateway"
  local map, remote = host.control("worldmap_smallmap"), host.control("linksscreen_link 0")
  host.key("Ctrl+Alt+F5", false)
  click("hud_hardware")
  host.expect_close(25)
  click("hud_hardware")
  local title, old_show = host.control("hw_title"), host.control(show)
  local toolbar = host.control("hud_hardware")
  host.key("Ctrl+Alt+F5", false)
  assert(not host.modal() and host.control("hud_hardware") ~= toolbar)
  assert(host.control("hw_title") == title and host.control(show) == old_show)
  host.install_modem()

  host.select_manifest("hardware-base", "wrong-source")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "not registered for this snapshot"))
  assert(host.control("hw_title") == title and host.control(show) == old_show)
  host.dismiss()

  host.select_manifest("hardware-base", "original")
  host.select_manifest(pack, "invalid")
  host.key("F5", false)
  assert(host.modal() and host.diagnostic() ~= "")
  assert(host.control("hw_title") == title and host.control(show) == old_show)
  assert(host.control("worldmap_smallmap") == map and host.control("linksscreen_link 0") == remote)
  host.dismiss()

  host.select_manifest(pack, "replacement")
  host.mouse(show, true)
  assert(host.pressed(show))
  host.key("F5", false)
  assert(host.diagnostic() == "" and not host.exists(show) and not host.exists("hw_title"))
  assert(host.caption("raw_modem") == "Bandwidth: 50 Gq/s")
  assert(host.bounds("raw_modem", "x") == 728 and host.bounds("raw_modem", "y") == 649)
  click("raw_modem")
  host.activate_retired(old_show)
  assert(not host.exists("gateway_background") and host.exists("raw_modem") and host.silent())

  click("raw_modem")
  assert(not host.exists("raw_modem") and not host.exists("worldmap_smallmap"))
  assert(host.tooltip("gateway_modem") == "Modem (3Gqs)")
  host.expect_close(40)
  click("gateway_close")
  host.expect_close(25)
  assert(host.control("worldmap_smallmap") == map and host.control("linksscreen_link 0") == remote)

  host.select_manifest(pack, "invalid")
  click("hud_hardware")
  assert(host.caption("raw_modem") == "Bandwidth: 3 Gq/s")
  click("leave")
  host.expect_close(40)
  assert(not host.exists("raw_modem") and host.control("worldmap_smallmap") == map)
  return nil
end

local function rejected()
  click("hud_finance")
  local accepted = host.control("finance_title")
  click("hud_hardware")
  assert(host.modal() and host.contains(host.diagnostic(), "outside supported range"))
  assert(host.control("finance_title") == accepted and host.silent())
  assert(not host.exists("keep") and not host.exists("hw_title"))
  return nil
end

return {
  entry = entry, modal = modal, reopen = reopen, transitions = transitions,
  replacement = replacement, reload = reload, rejected = rejected,
}
