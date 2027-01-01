-- SPDX-License-Identifier: GPL-3.0-or-later
local files, empty, other = "hud_swmenu 1", "hud_swmenu 2", "hud_swmenu 10"
local copier, deleter, first = "hud_software 0", "hud_software 1", "hud_version 0"

local function click(id)
  host.mouse(id, false)
end

local function menu_sound()
  host.expect_sound("sounds/softwaremenu.wav", 100)
end

local function settle()
  host.tick(500)
  menu_sound()
end

local function browse()
  host.move(files)
  settle()
end

local function grouping()
  assert(host.bounds(files, "x") == 3 and host.bounds(files, "y") == 678 and host.bounds(files, "w") == 100)
  host.tick(497)
  assert(host.bounds(files, "y") == 577)
  host.tick(1)
  assert(host.bounds(files, "y") == 576 and host.bounds(other, "y") == 678)
  menu_sound()
  host.down(files)
  host.down(empty)
  host.down(other)
  assert(host.presses() == 1)

  host.move(files)
  menu_sound()
  assert(host.caption(copier) == "File_Copier v2.0" and host.caption(deleter) == "File_Deleter v1.0")
  assert(not host.exists("hud_software 2"))
  assert(host.bounds(copier, "x") == 105 and host.bounds(deleter, "y") == 576)
  host.tick(250)
  assert(host.bounds(deleter, "y") == 559)
  host.move(copier)
  host.move_at(600, 730)
  assert(host.current() == copier and not host.highlighted())
  host.tick(999)
  assert(not host.exists(first))
  host.tick(1)
  menu_sound()
  assert(host.bounds(first, "x") == 247 and host.bounds(first, "w") == 120)
  assert(host.caption(first) == "File_Copier v1.0")
  for i = 1, 3 do assert(host.caption("hud_version " .. i) == "File_Copier v2.0") end
  assert(not host.exists("hud_version 4"))
  host.advance(500)

  local old = host.control(first)
  host.move(files)
  assert(host.control(first) == old and host.silent())
  host.move(empty)
  assert(not host.exists(copier) and not host.exists(first) and host.silent())
  browse()
  host.activate_retired(old)
  assert(host.exists(copier) and host.silent())
  click(copier)
  assert(not host.exists(files) and not host.modal() and host.version("File_Copier") == 2.0)
  host.tick(6200)
  assert(host.exists("filecopier_progress 1") and host.version("File_Copier") == 2.0)
  host.expect_sound("sounds/runsoftware.wav", 100)
  assert(host.unchanged())
  return nil
end

local function deadline()
  settle()
  browse()
  host.move(copier)
  host.move("hud_status")
  host.tick(1000)
  assert(not host.exists(first))
  host.move(copier)
  host.tick(1995)
  assert(not host.exists(first))
  host.move(deleter)
  host.move(copier)
  host.passive()
  host.release_at(601, 731)
  assert(host.exists(files))
  host.speed(0)
  host.tick(2000)
  assert(not host.exists(first))
  host.speed(1)
  host.tick(1)
  assert(host.exists(first))
  menu_sound()
  host.release("software-passive")
  host.down_at(600, 730)
  assert(host.exists(files))
  host.key("Escape", false)
  host.release_other(true)
  host.release_other(false)
  assert(host.exists(files))
  host.release_at(600, 730)
  assert(not host.exists(files) and host.silent())
  return nil
end

local function stale()
  settle()
  browse()
  click(copier)
  assert(not host.exists(files) and not host.modal() and host.silent())
  click("hud_software")
  settle()
  browse()
  host.format()
  click(copier)
  assert(not host.exists(files) and not host.modal() and host.silent())
  return nil
end

local function stale_identity()
  settle()
  browse()
  assert(host.caption(copier) == "File_Copier v2.0")
  host.replace_program()
  click(copier)
  assert(not host.exists(files) and not host.modal() and host.diagnostic() == "")
  assert(not host.exists("svb_priority 0") and host.silent(), "A stale row launched the replacement file")

  click("hud_software")
  settle()
  browse()
  click(copier)
  assert(not host.modal() and host.exists("filecopier_progress 1"))
  host.expect_sound("sounds/runsoftware.wav", 100)
  return nil
end

local function replacement_stale_identity()
  host.tick(100)
  assert(host.caption("quick_copy") == "File_Copier v2.0")
  host.replace_program()
  click("quick_copy")
  assert(host.modal() and host.contains(host.diagnostic(), "Software selection is stale"))
  assert(not host.exists("svb_priority 0") and host.silent(), "A replacement view launched a different file")
  return nil
end

local function legacy_rounded_launch()
  host.tick(100)
  assert(host.caption("quick_copy") == "File_Copier v2.0")
  click("quick_copy")
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.version("File_Copier") == 2.0, "The legacy row failed to launch the exact-version copy")
  host.expect_sound("sounds/runsoftware.wav", 35)
  return nil
end

local function duplicate_identity()
  settle()
  browse()
  host.move(copier)
  host.tick(1001)
  menu_sound()
  host.advance(500)
  local second = "hud_version 1"
  assert(host.caption(first) == "File_Copier v2.0" and host.caption(second) == host.caption(first))
  host.replace_program()
  click(second)
  assert(not host.exists(files) and not host.modal() and host.diagnostic() == "")
  assert(not host.exists("svb_priority 0") and host.silent(), "The second row launched the first copy")
  return nil
end

local function invalid_candidate()
  settle()
  host.move(files)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid software launch candidate"))
  assert(not host.exists(copier) and not host.exists("svb_priority 0") and host.silent())
  return nil
end

local function rescan()
  settle()
  host.move_at(600, 730)
  local normal = host.rgb(4, 577)
  host.remove_utilities()
  host.move(files)
  menu_sound()
  assert(not host.exists(copier))
  host.move_at(600, 730)
  local selected = host.rgb(4, 577)
  assert(selected ~= normal)
  host.move(empty)
  assert(host.silent())
  host.move_at(600, 730)
  assert(host.rgb(4, 577) == selected)
  for i = 1, 2 do
    host.move(files)
    menu_sound()
  end
  host.install("File_Copier")
  host.move(files)
  menu_sound()
  assert(host.exists(copier))
  return nil
end

local function siblings()
  settle()
  local menu = host.control(files)
  click("hud_status")
  assert(host.exists("status_title") and host.control(files) == menu)
  click("worldmap_smallmap")
  assert(host.exists("worldmap_largemap") and host.control(files) == menu)
  click("hud_hardware")
  click("hw_showgateway")
  assert(host.exists("gateway_background") and host.control(files) == menu)
  click("hud_software")
  assert(not host.exists(files) and host.exists("gateway_background"))
  host.install("Unknown_App")
  click("hud_software")
  assert(host.exists(files) and not host.modal())
  host.tick(600)
  host.move(files)
  assert(host.caption("hud_software 2") == "Unknown_App v1.0")
  return nil
end

local function full()
  settle()
  browse()
  assert(host.caption(copier) == "Tool_0 v1.0")
  assert(host.caption("hud_software 255") == "Tool_255 v1.0")
  assert(not host.exists("hud_software 256"))
  return nil
end

local function missing()
  host.tick(100)
  host.format()
  click("quick_copy")
  assert(host.modal() and host.contains(host.diagnostic(), "stale"))
  assert(host.exists("quick_copy") and not host.exists("filecopier_progress 1") and host.silent())
  return nil
end

local function replacement()
  assert(not host.exists(files) and host.silent())
  assert(host.bounds("quick_copy", "y") == 500)
  host.tick(50)
  assert(host.bounds("quick_copy", "y") == 450)
  host.tick(50)
  assert(host.bounds("quick_copy", "y") == 400)
  host.release_at(600, 730)
  assert(host.exists("quick_copy"))
  click("quick_copy")
  assert(not host.exists("quick_copy") and host.exists("filecopier_progress 1"))
  host.expect_sound("sounds/runsoftware.wav", 35)
  return nil
end

local function rollback()
  local row = host.control("quick_copy")
  click("bad_menu")
  assert(host.modal() and host.diagnostic() ~= "" and host.silent())
  assert(not host.exists("duplicate") and host.control("quick_copy") == row)
  host.dismiss()
  click("bad_menu")
  assert(not host.modal() and host.diagnostic() == "" and host.silent())
  return nil
end

local function reload()
  settle()
  host.key("Ctrl+Alt+F5", false)
  click("hud_software")
  click("hud_software")
  settle()
  local retained = host.control(files)
  local toolbar = host.control("hud_software")
  host.key("Ctrl+Alt+F5", false)
  assert(not host.modal() and host.control("hud_software") ~= toolbar)
  assert(host.control(files) == retained)
  browse()
  host.move(copier)
  host.tick(500)
  local old_category = host.control(files)
  host.edit("edited")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(files) ~= old_category and not host.exists(copier))
  assert(host.current() == "edited_software 0" and host.silent())
  host.tick(400)
  assert(not host.exists("edited_version 0"))
  host.tick(200)
  menu_sound()
  host.advance(500)

  local edited = "edited_version 0"
  assert(host.bounds(edited, "w") == 137 and host.caption(edited) == "File_Copier v1.0")
  host.move(files)
  assert(host.exists(edited) and host.silent())
  local category, version = host.control(files), host.control(edited)
  host.edit("rejected")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected version menu"))
  assert(host.control(files) == category and host.control(edited) == version and host.silent())
  host.dismiss()

  local function label_ink(id)
    host.move(id)
    return host.ink(host.bounds(id, "x") + 5, host.bounds(id, "y"),
      host.bounds(id, "w") - 35, host.bounds(id, "h"), 190)
  end
  local market_ink = label_ink(edited)
  host.edit("edited")
  host.edit_label("view-label-choice")
  host.key("F5", false)
  local why = host.diagnostic()
  assert(not host.modal() and why == "", why)
  assert(host.caption(edited) == "Copier v1.0")
  local view_ink = label_ink(edited)
  assert(view_ink > 0 and view_ink < market_ink, "Reload did not redraw the shorter label")
  category, version = host.control(files), host.control(edited)

  host.edit_label("bad-label-choice")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Unavailable software label source"))
  assert(host.control(files) == category and host.control(edited) == version)
  assert(host.caption(edited) == "Copier v1.0")
  host.dismiss()
  host.edit_label("view-label-choice")

  host.edit("adjusted")
  local held_x, held_y = host.bounds(edited, "x") + 1, host.bounds(edited, "y") + 1
  host.mouse(edited, true)
  assert(host.pressed(edited))
  local held_toolbar = host.control("hud_software")
  host.key("Ctrl+Alt+F5", false)
  assert(host.control("hud_software") == held_toolbar and host.pressed(edited))
  host.key("F5", false)
  assert(host.diagnostic() == "" and not host.exists(edited))
  assert(host.current() == first and host.highlighted() and not host.pressed(first))
  assert(host.bounds(first, "w") == 120 and host.caption(first) == "Copier v1.0")
  host.release_at(held_x, held_y)
  host.activate_retired(version)
  assert(host.exists(first) and host.launched_version() == -1 and host.silent())

  host.move(first)
  local root_control, old_program = host.control(files), host.control(first)
  local before = host.record()
  host.edit("duplicate-restore")
  host.key("F5", false)
  why = host.diagnostic()
  assert(host.modal() and host.contains(why, "Duplicate software menu restore choice"), why)
  assert(host.control(files) == root_control and host.control(first) == old_program and host.record() == before)
  assert(host.silent())
  host.dismiss()

  host.move(first)
  host.edit("root-only")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(files) ~= root_control)
  assert(not host.exists(copier) and not host.exists(first) and host.current() == "")
  host.activate_retired(old_program)
  assert(host.launched_version() == -1 and host.record() == before and host.silent())
  browse()
  host.move(copier)
  host.tick(1001)
  menu_sound()
  host.advance(500)
  click(first)
  assert(not host.exists(files) and host.launched_version() == 1)
  host.expect_sound("sounds/runsoftware.wav", 100)

  host.edit("rejected")
  click("hud_software")
  settle()
  browse()
  assert(host.bounds(copier, "w") == 136 and not host.exists("edited_software 0"))
  return nil
end

local function reload_routing()
  settle()
  browse()
  local old_header = host.control("hud_location")
  local category = host.control(files)
  host.key("F5", false)
  local header = host.control("hud_location")
  assert(header ~= old_header and host.control(files) == category and not host.modal())

  host.key("Shift+F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Selected desktop reload target is unavailable"))
  assert(host.control("hud_location") == header and host.control(files) == category)
  host.dismiss()
  host.key("F5", false)
  assert(not host.modal() and host.control("hud_location") ~= header and host.control(files) == category)
  return nil
end

return { grouping = grouping, deadline = deadline, stale = stale, stale_identity = stale_identity, rescan = rescan, siblings = siblings,
         full = full, replacement = replacement, replacement_stale_identity = replacement_stale_identity,
         legacy_rounded_launch = legacy_rounded_launch,
         duplicate_identity = duplicate_identity, invalid_candidate = invalid_candidate,
         rollback = rollback, missing = missing, reload = reload, reload_routing = reload_routing }
