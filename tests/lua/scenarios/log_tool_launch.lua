-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
  host.mouse(id, false)
end

local function select_program(title)
  click("hud_software")
  host.tick(600)
  host.point_at("hud_swmenu 1")
  host.tick(600)
  local row = host.find_control("hud_software ", title)
  assert(row ~= "", title .. " is absent from the Software menu")
  host.point_at(row)
  assert(host.current() == row, "The Software row is obscured by " .. host.current())
  click(row)
end

local function launch(title, version, prefix)
  select_program(title)
  local instance = host.selected_instance()
  local selected, installed_version = host.selected_title(), host.selected_version()
  assert(instance > 0 and selected == title and installed_version == version,
         ("Expected %s v%s, got %s v%s (modal %s, %s)"):format(
           title, version, selected, installed_version, tostring(host.modal()), host.diagnostic()))
  assert(host.diagnostic() == "" and host.caption("svb_priority 0") == title)
  local close = prefix .. "_close " .. instance
  local control = host.control(close)
  host.activate("svb_priority 0")
  host.tick(1)
  assert(host.diagnostic() == "" and host.control(close) == control, "CPU reopen replaced the log tool")
  click(close)
  host.tick(1)
  assert(host.task_count() == 0 and not host.exists(close) and not host.exists("svb_priority 0"),
         "Closing the log tool left a task or controls")
end

local function play()
  local custom = host.custom()
  if custom then
    select_program("Log_Modifier")
    assert(host.modal() and host.diagnostic() == "" and host.task_count() == 0 and not host.exists("svb_priority 0"),
           "Replacement admitted the bundled Log Modifier")
    host.dismiss()
  end
  launch(custom and "Pack_Log_Delete" or "Log_Deleter", 1.5, "logdeleter")
  launch(custom and "Pack_Log_Recover" or "Log_UnDeleter", 2, "logundeleter")
  launch(custom and "Pack_Log_Edit" or "Log_Modifier", 3, "logmodifier")
  return nil
end

return {play = play}
