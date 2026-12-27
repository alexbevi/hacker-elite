-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
  host.mouse(id, false)
end

local function select_program(title, category)
  click("hud_software")
  host.tick(600)
  host.point_at("hud_swmenu " .. category)
  host.tick(600)
  local row = host.find_control("hud_software ", title)
  assert(row ~= "", title .. " is absent from the Software menu")
  host.point_at(row)
  assert(host.current() == row, "The Software row is obscured by " .. host.current())
  click(row)
end

local function launch(title, version, prefix, category, bypass_kind)
  select_program(title, category or 1)
  local instance = host.selected_instance()
  local selected, installed_version = host.selected_title(), host.selected_version()
  assert(instance > 0 and selected == title and installed_version == version,
         ("Expected %s v%s, got %s v%s (modal %s, %s)"):format(
           title, version, selected, installed_version, tostring(host.modal()), host.diagnostic()))
  assert(host.diagnostic() == "" and host.caption("svb_priority 0") == title)
  if bypass_kind then assert(host.selected_bypass_kind() == bypass_kind) end
  local close = prefix .. "_close " .. instance
  local control = host.control(close)
  host.activate("svb_priority 0")
  host.tick(1)
  assert(host.diagnostic() == "" and host.control(close) == control, "CPU reopen replaced the task control")
  click(close)
  host.tick(1)
  assert(host.task_count() == 0 and not host.exists(close) and not host.exists("svb_priority 0"),
         "Closing the tool left a task or controls")
end

local function expect_declined(title, category)
  select_program(title, category)
  assert(host.modal() and host.diagnostic() == "" and host.task_count() == 0 and not host.exists("svb_priority 0"),
         "Replacement admitted " .. title)
  host.dismiss()
end

local function play()
  local custom = host.custom()
  if custom then
    expect_declined("Log_Modifier", 1)
    expect_declined("Decypher", 4)
  end
  launch(custom and "Pack_Log_Delete" or "Log_Deleter", 1.5, "logdeleter")
  launch(custom and "Pack_Log_Recover" or "Log_UnDeleter", 2, "logundeleter")
  launch(custom and "Pack_Log_Edit" or "Log_Modifier", 3, "logmodifier")
  launch(custom and "Pack_Decrypter" or "Decrypter", 1.5, "decrypter", 4)
  launch(custom and "Pack_Decypher" or "Decypher", 2.5, "decypher", 4)
  launch(custom and "Pack_Firewall_Disabler" or "Firewall_Disable", 1.5, "firewalldisable", 3)
  launch(custom and "Pack_Proxy_Disabler" or "Proxy_Disable", 2.5, "proxydisable", 3)
  return nil
end

local function password_tools()
  local custom = host.custom()
  launch(custom and "Pack_Password_Tool" or "Password_Breaker", 2.5, "passwordbreaker", 4)
  launch(custom and "Pack_Dictionary_Tool" or "Dictionary_Hacker", 1.0, "dictionaryhacker", 4)
  return nil
end

local function lan_title()
  return host.custom() and "Pack_Lan_Scan" or "LAN_Scan"
end

local function lan_without_view()
  expect_declined(lan_title(), 6)
  return nil
end

local function lan_with_view()
  launch(lan_title(), 2.5, "lanscan", 6)
  return nil
end

local function bypass_title()
  return host.custom() and "Pack_Monitor_Tool" or "Monitor_Bypass"
end

local function bypass_without_analyser()
  expect_declined(bypass_title(), 5)
  return nil
end

local function bypass_with_analyser()
  launch(bypass_title(), 2.5, "sbypass", 5, 4)
  return nil
end

return {
  play = play,
  password_tools = password_tools,
  lan_without_view = lan_without_view,
  lan_with_view = lan_with_view,
  bypass_without_analyser = bypass_without_analyser,
  bypass_with_analyser = bypass_with_analyser,
}
