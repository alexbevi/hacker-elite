-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
  host.mouse(id, false)
end

local function select_program(program, category)
  click("hud_software")
  host.tick(600)
  host.point_at("hud_swmenu " .. (category or 2))
  host.tick(600)
  local row = host.find_control("hud_software ", program)
  assert(row ~= "", program .. " is absent from the Software menu")
  click(row)
end

local function launch(program, category)
  select_program(program, category)
  assert(host.selected_title() == program, program .. " did not launch")
  return host.selected_task()
end

local function reopen()
  host.tick(1)
  assert(host.exists("svb_priority 0"), "Missing Gateway driver CPU row")
  host.activate("svb_priority 0")
  host.tick(1)
  assert(host.diagnostic() == "", "CPU reopen rejected the Gateway driver")
end

local function bounds(id, expected)
  for axis, coordinate in pairs(expected) do
    assert(host.bounds(id, axis) == coordinate, id .. " has unexpected " .. axis)
  end
end

local function sensor(custom)
  local program = "Motion_Sensor"
  if custom then
    select_program(program)
    assert(host.modal() and host.task_instance(program) == 0 and host.diagnostic() == "",
           "Replacement admitted the installed bundled driver")
    host.dismiss()
    program = "Pack_Motion_Sensor"
    assert(host.install_program(program, 2.5, 1, 2) ~= 0, "Could not install the replacement sensor")
  end
  local id = "motionsensor_main " .. launch(program)
  if custom then
    assert(host.task_version(host.capture_selected_task()) == 2.5, "The task lost its installed driver version")
    assert(not host.exists(id), "Deferred indicator appeared on launch")
    reopen()
  end
  local control = host.control(id)
  local area = custom and {x = 277, y = 35, w = 43, h = 7} or {x = 280, y = 20, w = 40, h = 5}
  bounds(id, area)
  assert(host.tooltip(id) == "Shows the status of the Motion Sensor on your gateway")
  reopen()
  assert(host.control(id) == control and host.caption("svb_priority 0") == program,
         "CPU reopen replaced the indicator or changed its task title")
  assert(host.rgb(area.x + 3, area.y + 2) == (custom and 0x204060 or 0x333333), "Unexpected idle color")

  host.set_speed(3)
  host.set_proximity(2)
  host.tick(150)
  assert(host.speed() == (custom and 2 or 1) and host.control(id) == control,
         "Motion change did not update the live sensor at the expected speed")
  local busy = custom and "Movement detected" or "There is more than one person near your gateway"
  assert(host.tooltip(id) == busy)
  local fill = custom and 0x4080c0 or 0xff4d4d
  local outline = custom and 0xd2e6fa or 0xffffff
  assert(host.rgb(area.x + 3, area.y + 2) == fill, "Unexpected busy color")
  assert(host.rgb(area.x + 1, area.y) == fill, "Inactive indicator displayed an outline")
  host.point_at(id)
  assert(host.current() == id and host.rgb(area.x + 1, area.y) == outline, "Unexpected hovered outline")
  host.down(id)
  assert(host.pressed(id) and host.rgb(area.x + 1, area.y) == outline, "Unexpected pressed outline")
  click(id)
  assert(not host.exists(id) and host.task_instance(program) == 0, "Indicator did not dismiss")
end

local function revealing(id, caption)
  local visible = host.caption(id)
  assert(#visible > 0 and #visible < #caption and caption:sub(1, #visible) == visible,
         "Unexpected caption reveal for " .. id)
end

local function confirmation(custom)
  local baseline = host.gateway_snapshot()
  local suffix = " " .. launch("Gateway_Nuke")
  local title = "gatenuke_title" .. suffix
  local control = host.control(title)
  local area = custom and {x = 66, y = 20, w = 116, h = 15} or {x = 40, y = 20, w = 107, h = 15}
  bounds(title, area)
  assert(host.caption(title) == (custom and "Confirm?" or "Nuke Gateway?"))
  assert(host.rgb(area.x + 1, area.y + 1) == 0x204080, "Title lost its idle background")
  host.point_at(title)
  assert(host.current() == title and host.rgb(area.x + 1, area.y + 1) == 0x804020,
         "Title lost its highlighted background")
  host.down(title)
  assert(not host.pressed(title), "Title became a pressable control")
  reopen()
  assert(host.control(title) == control, "CPU reopen replaced the confirmation")

  local prompt = host.caption(title)
  host.show_modal()
  host.activate("gatenuke_yes" .. suffix)
  host.tick(900)
  assert(host.modal() and host.caption(title) == prompt and host.gateway_snapshot() == baseline,
         "Gateway confirmation ran behind a modal")
  host.dismiss()
  host.tick(0)

  local armed = custom and "Continue?" or "Are you sure?"
  host.tick(500)
  revealing(title, armed)
  host.tick(400)
  assert(host.gateway_snapshot() == baseline and host.caption(title) == armed and host.control(title) == control,
         "Arming changed the Gateway or replaced the title control")
  click("gatenuke_no" .. suffix)
  assert(host.gateway_snapshot() == baseline and host.task_instance("Gateway_Nuke") == 0, "No did not cancel")

  local device = "Gateway Self Destruct"
  local files = host.files_snapshot()
  assert(host.has_device(device), "Fixture is missing the installed Gateway device")
  host.set_device(device, false)
  suffix = " " .. launch("Gateway_Nuke")
  title = "gatenuke_title" .. suffix
  click("gatenuke_yes" .. suffix)
  click("gatenuke_yes" .. suffix)
  local missing = custom and "Device absent" or "No explosives found"
  host.tick(700)
  revealing(title, missing)
  host.tick(450)
  assert(host.caption(title) == missing and not host.gateway_replaced() and host.files_snapshot() == files,
         "A driver without the installed device changed the Gateway")
  click("gatenuke_yes" .. suffix)
  if custom then
    assert(host.task_instance("Gateway_Nuke") > 0 and host.caption(title) == missing,
           "The replacement dismissed its notice on confirm")
    click("gatenuke_no" .. suffix)
  end
  assert(host.task_instance("Gateway_Nuke") == 0, "Missing-device confirmation did not close")
  host.set_device(device, true)
end

local function starter_files()
  assert(host.file_at(14) == "File_Copier" and host.file_at(15) == "File_Deleter" and host.file_at(17) == "Tutorial",
         "Replacement Gateway did not restore the starter files")
end

local function replacement(custom, mode)
  local link = host.link_index("128.185.0.8")
  assert(link >= 0, "Missing Internal Services fixture link")
  click("linksscreen_link " .. link)
  for _ = 1, 15 do
    if not host.exists("dialler.number") then break end
    host.tick(110)
  end
  assert(host.connected(), "Fixture could not dial Internal Services")

  local analyser = host.control("hud_analyser")
  local lan = host.control("hud_lanview")
  local finance = host.control("hud_finance")
  local status = mode == "keep-status" or mode == "close-status"
  local pane_title = status and "status_title" or "analysis_close"
  click(status and "hud_status" or "hud_analyser")
  local pane = host.control(pane_title)
  host.set_gateway_instance(7)
  local gateway = host.gateway_snapshot()
  local balance = host.balance()
  local old_files = {}
  for index = 1, host.file_entry_count() do
    local id = host.file_id(index)
    if id ~= 0 then old_files[#old_files + 1] = id end
  end
  local suffix = " " .. launch("Gateway_Nuke")
  click("gatenuke_yes" .. suffix)
  assert(host.control(pane_title) == pane, "Driver launch replaced the selected pane")

  local overlay = mode == "close-overlays" or mode == "reopen-overlays" or mode == "reject-overlay"
                  or mode == "reject-toolbar"
  local layout, launcher, driver, security
  if overlay then
    click("hud_hardware")
    click("hw_showgateway")
    layout = host.control("gateway_close")
    security = host.tooltip("gateway_security 0")
    assert(not host.exists("worldmap_smallmap"))
    click("hud_software")
    host.tick(600)
    launcher = host.control("hud_swmenu 2")
    host.point_at("hud_swmenu 2")
    host.tick(600)
    driver = host.control(host.find_control("hud_software ", "Gateway_Nuke"))
  end

  click("gatenuke_yes" .. suffix)
  local rejected = {
    ["reject-toolbar"] = "Replacement toolbar rejected",
    ["reject-pane"] = "Invalid gateway loss pane decision",
    ["reject-overlay"] = "Invalid gateway loss overlay decision",
  }
  if rejected[mode] then
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, rejected[mode]), diagnostic)
    assert(host.gateway_snapshot() == gateway and host.connected() and host.storage_unchanged(),
           "Rejected gateway publication changed the live gateway, connection or save")
    assert(host.control("hud_analyser") == analyser and host.control("hud_lanview") == lan
           and host.control("hud_finance") == finance)
    if overlay then
      assert(host.control("gateway_close") == layout and host.control("hud_swmenu 2") == launcher
             and host.control(host.find_control("hud_software ", "Gateway_Nuke")) == driver
             and not host.exists("worldmap_smallmap"))
    else
      assert(host.control(pane_title) == pane)
    end
    return nil
  end
  assert(host.gateway_replaced() and host.gateway_number("instance") == 8 and host.balance() == balance
         and host.gateway_number("proximity") == 0, "Gateway replacement identity or balance changed")
  assert(not host.connected() and host.route_address(1) == "127.0.0.1" and host.route_address(2) == "",
         "Replacement Gateway kept a remote route")
  assert(host.gateway_number("devices") == 0 and host.gateway_number("upgrades") == 0
         and host.gateway_definition() == "Gateway ALPHA       ")
  assert(host.gateway_number("cpus") == 1 and host.gateway_number("cpu") == (custom and 80 or 60)
         and host.gateway_number("memory") == 24 and host.gateway_number("modem") == 1,
         "Replacement Gateway has unexpected hardware")
  starter_files()
  for _, id in ipairs(old_files) do
    assert(not host.has_file(id), "Replacement reused an old file identity")
  end
  assert(host.task_instance("Gateway_Nuke") == 0 and not host.exists("hud_analyser") and not host.exists("hud_lanview"),
         "Replacement kept the old task or upgrade controls")
  assert(host.control("hud_finance") == finance)
  if overlay then
    host.activate_retired(layout)
    host.activate_retired(launcher)
    host.activate_retired(driver)
    if mode == "reopen-overlays" then
      assert(host.control("gateway_close") ~= layout and host.control("hud_swmenu 2") ~= launcher)
      assert(host.tooltip("gateway_security 0") ~= security and not host.exists("worldmap_smallmap"))
      assert(host.find_control("hud_software ", "Gateway_Nuke") == "")
      host.point_at("hud_swmenu 1")
      host.tick(600)
      assert(host.find_control("hud_software ", "File_Copier") ~= "", "Reopened launcher missed the starter files")
      click("hud_software")
      click("gateway_close")
    else
      assert(not host.exists("gateway_close") and not host.exists("hud_swmenu 2"))
    end
    assert(host.exists("worldmap_smallmap"), "Retiring the layout did not restore the compact map")
  end
  if mode == "keep-status" then
    assert(host.control(pane_title) == pane, "Gateway loss rebuilt the retained Status pane")
    click(pane_title)
    assert(not host.exists(pane_title), "The retained Status pane could not close")
  else
    assert(not host.exists(pane_title), "Gateway loss kept a pane selected for retirement")
    host.activate_retired(pane)
  end
  host.activate_retired(analyser)
  host.activate_retired(lan)
  click("hud_finance")
  assert(host.exists("finance_title") and not host.modal() and host.diagnostic() == "",
         "Retired toolbar control interfered with a live action")
  assert(host.world_round_trips(), "Replacement Gateway state did not round trip")
  assert(host.diagnostic() == "", "Gateway driver reported a controller error")
  return nil
end

local function gateway_loss_case(mode)
  click("okbutton 0 0 127.0.0.1")
  host.tick(1000)
  return replacement(false, mode)
end

local function launch_campaign(program)
  launch(program, 10)
  return host.capture_selected_task()
end

local function faith_cues(custom)
  return host.sounds("sounds/faith.wav", custom and 50 or 25)
end

local function deadline(seconds)
  return (host.millis() // 1000 + seconds) * 1000
end

local function released_revelation(seconds, program)
  host.set_campaign_fact("revelation-released", 1)
  local gateway = host.gateway_snapshot()
  host.silent()
  local task = launch_campaign(program)
  assert(host.task_version(task) == 2.5 and host.caption("svb_priority 0") == program,
         "The CPU panel did not select the installed Revelation version")
  local revelation, run = "sounds/revelation.wav", "sounds/runsoftware.wav"
  local expected = program == "Revelation" and revelation .. "\n" .. run or run
  assert(host.played_sounds(revelation, run) == expected, "Unexpected Revelation launch cue order")
  host.set_speed(1)
  host.tick(deadline(seconds) - host.millis())
  assert(host.gateway_snapshot() == gateway and host.task_live(task),
         "Revelation reset the Gateway with the campaign release flag set")
  host.remove_task(task)
  host.set_campaign_fact("revelation-released", 0)
end

local function faith_without_revelation(program, custom)
  local file = host.install_program(program, 1.0, 1, 10)
  assert(file ~= 0, "Could not install the older Faith executable")
  launch_campaign(program)
  assert(faith_cues(custom) == 0, "Faith played its CPU cue before receiving work")
  host.tick(110)
  host.update_notice(host.millis())
  local notice = custom and "No active release." or "No Revelation task is running on this gateway."
  assert(faith_cues(custom) == 1 and host.task_instance(program) == 0 and host.modal()
         and host.notice() == notice,
         "Faith did not complete with its local-only notice")
  host.dismiss()
  return file
end

local function faith_purge(custom, old_file, programs)
  local first_release = launch_campaign(programs.revelation)
  local next_release = launch_campaign("Revelation")
  assert(next_release ~= first_release, "A second Revelation launch reused a live handle")
  local old_faith = launch_campaign(programs.faith)
  faith_cues(custom)
  host.tick(110)
  host.tick(110)
  assert(faith_cues(custom) == 2 and host.task_live(old_faith) and host.task_live(first_release)
         and host.task_live(next_release) and not host.modal(), "Older Faith did not keep waiting on each CPU tick")

  local version = custom and 2.0 or 2.5
  assert(host.erase_program(old_file) and host.install_program(programs.faith, version, 1, 10) ~= 0,
         "Could not install the replacement Faith executable")
  local gateway = host.gateway_snapshot()
  local faith = launch_campaign(programs.faith)
  assert(host.task_version(faith) == version, "Faith did not retain the installed version")
  faith_cues(custom)
  host.tick(110)
  host.update_notice(host.millis())
  local notice = custom and "Local release retired." or "Faith purged the local Revelation task."
  local selected = custom and next_release or first_release
  local surviving = custom and first_release or next_release
  if custom then
    local cues = host.played_sounds("sounds/faith.wav", "sounds/close.wav")
    assert(cues == "sounds/faith.wav\nsounds/close.wav", "Faith feedback did not follow CPU task order")
  else
    assert(faith_cues(false) == 2, "Both Faith outcomes should play a cue")
  end
  assert(not host.task_live(faith) and not host.task_live(selected) and host.task_live(surviving)
         and host.task_live(old_faith) and host.gateway_snapshot() == gateway
         and host.modal() and host.notice() == notice,
         "Faith did not purge the selected Revelation at the selected version boundary")
  host.remove_task(surviving)
  host.remove_task(old_faith)
  host.dismiss()
  host.tick(15000)
  assert(host.gateway_snapshot() == gateway and host.diagnostic() == "", "Purged Revelation left a pending reset")
  return gateway
end

local function cpu_order_after_purge(gateway, programs)
  local revelation = launch_campaign(programs.revelation)
  local faith = launch_campaign(programs.faith)
  local later = host.add_work_counter("Later_Task")
  host.tick(110)
  assert(not host.task_live(revelation) and not host.task_live(faith)
         and host.task_live(later) and host.work_count() == 0, "A shifted task received work in the current turn")
  host.tick(110)
  assert(host.work_count() > 0 and host.gateway_snapshot() == gateway, "The shifted task did not resume next cycle")
  host.remove_task(later)
  host.dismiss()
end

local function revelation_deadline(custom, gateway, seconds, program)
  local files = host.files_snapshot()
  local task = launch_campaign(program)
  local reset_at = deadline(seconds)
  host.tick(2000)
  local younger = launch_campaign(program)
  host.tick(reset_at - 100 - host.millis())
  assert(host.gateway_snapshot() == gateway and host.task_live(task) and host.task_live(younger),
         "Gateway reset before the first launch reached its selected deadline")
  host.tick(100)
  if custom then
    assert(host.gateway_snapshot() == gateway and host.task_live(task),
           "Revelation bypassed the replacement's deferred route")
    host.tick(0)
  end
  assert(host.gateway_replaced() and host.gateway_number("instance") == 9 and host.gateway_number("proximity") == 0
         and host.gateway_number("cpus") == 1 and host.gateway_number("cpu") == (custom and 80 or 60)
         and host.gateway_number("devices") == 0 and host.files_snapshot() ~= files and not host.connected()
         and not host.task_live(task) and host.exists("disconnectedscreen_click 0 127.0.0.1"),
         "Revelation did not replace the Gateway and retire at its deadline without an installed device")
  assert(host.task_live(younger), "The younger Revelation shared the first launch's deadline")
  host.remove_task(younger)
  starter_files()
  host.tick(1000)
  assert(host.gateway_number("instance") == 9 and host.diagnostic() == "", "Revelation repeated the reset")
end

local function campaign_programs()
  local custom = host.custom()
  click("disconnectedscreen_click 0 127.0.0.1")
  host.tick(1000)
  assert(host.install_program("Revelation", 2.5, 3, 10) ~= 0, "Could not install Revelation")
  host.set_proximity(2)
  local programs = {revelation = "Revelation", faith = "Faith"}
  if custom then
    programs = {revelation = "Pack_Revelation", faith = "Pack_Faith"}
    assert(host.install_program(programs.revelation, 2.5, 3, 10) ~= 0, "Could not install the replacement Revelation")
    local declined = host.install_program("Faith", 1.0, 1, 10)
    assert(declined ~= 0, "Could not install the bundled Faith fixture")
    select_program("Faith", 10)
    assert(host.modal() and host.task_instance("Faith") == 0 and host.diagnostic() == "",
           "Replacement admitted the bundled Faith executable")
    host.dismiss()
    assert(host.erase_program(declined))
  end
  local seconds = custom and 12 or 11
  released_revelation(seconds, programs.revelation)
  local gateway = faith_purge(custom, faith_without_revelation(programs.faith, custom), programs)
  cpu_order_after_purge(gateway, programs)
  revelation_deadline(custom, gateway, seconds, programs.revelation)
  return nil
end

local function play()
  assert(host.exists("hud_analyser") and host.exists("hud_lanview"), "Installed HUD upgrade unavailable")
  click("okbutton 0 0 127.0.0.1")
  host.tick(1000)
  local custom = host.custom()
  sensor(custom)
  confirmation(custom)
  replacement(custom)
  return nil
end

local function reload_devices()
  click("okbutton 0 0 127.0.0.1")
  host.tick(1000)
  local sensor_id = "motionsensor_main " .. launch("Motion_Sensor")
  local sensor_handle = host.capture_selected_task()
  local cpu = host.control("svb_priority 0")
  local old_sensor = host.control(sensor_id)
  host.set_proximity(2)
  host.tick(150)
  assert(host.tooltip(sensor_id) == "There is more than one person near your gateway")
  host.point_at(sensor_id)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.task_live(sensor_handle) and host.control("svb_priority 0") == cpu)
  assert(host.control(sensor_id) ~= old_sensor and host.bounds(sensor_id, "x") == 300)
  assert(host.tooltip(sensor_id) == "There is more than one person near your gateway")
  assert(host.rgb(303, 22) == 0x4080c0)
  host.activate_retired(old_sensor)
  host.tick(1)
  assert(host.task_live(sensor_handle))
  host.set_proximity(0)
  host.tick(150)
  assert(host.rgb(303, 22) == 0x333333, "Reloaded sensor stopped observing proximity")
  click(sensor_id)
  assert(not host.task_live(sensor_handle))

  local suffix = " " .. launch("Gateway_Nuke")
  local handle = host.capture_selected_task()
  cpu = host.control("svb_priority 0")
  local title = "gatenuke_title" .. suffix
  local yes = "gatenuke_yes" .. suffix
  local old_yes = host.control(yes)
  click(yes)
  host.tick(300)
  local caption = host.caption(title)
  revealing(title, "Are you sure?")
  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.task_live(handle) and host.control("svb_priority 0") == cpu)
  assert(host.bounds(title, "x") == 65, "Reload lost the armed confirmation state")
  assert(host.caption(title):sub(1, #caption) == caption, "Reload restarted the caption reveal")
  host.activate_retired(old_yes)
  host.tick(1)
  assert(host.task_live(handle) and not host.gateway_replaced(), "The old confirmation accepted a release")
  local accepted = host.control(title)
  host.select_manifest("device-reload", "bad")
  host.point_at(title)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Unknown caption reveal"))
  assert(host.control(title) == accepted and host.task_live(handle) and host.control("svb_priority 0") == cpu)
  host.dismiss()
  host.select_manifest("device-reload", "reserved-action")
  host.point_at(title)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid interactive task action"))
  assert(host.control(title) == accepted and host.task_live(handle) and not host.gateway_replaced())
  host.dismiss()
  host.tick(450)
  assert(host.caption(title) == "Are you sure?" and not host.gateway_replaced())
  host.select_manifest("device-reload", "hold-close")
  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  click("gatenuke_no" .. suffix)
  assert(host.task_live(handle) and host.diagnostic() == "", "The reloaded window ignored its close route")

  host.select_manifest("device-reload", "moved")
  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  click("gatenuke_no" .. suffix)
  assert(not host.task_live(handle) and not host.gateway_replaced())
  return nil
end

local function deferred_campaign_order(expected)
  if host.exists("okbutton 0 0 127.0.0.1") then
    click("okbutton 0 0 127.0.0.1")
    host.tick(1000)
  end
  host.set_speed(1)
  assert(host.install_program("Revelation", 2.5, 3, 10) ~= 0)
  assert(host.install_program("Faith", 2.5, 1, 10) ~= 0)
  local gateway = host.gateway_snapshot()
  local revelation = launch_campaign("Revelation")
  local reset_at = deadline(11)
  local faith = launch_campaign("Faith")
  host.tick(reset_at - host.millis())
  assert(host.task_live(revelation) and host.task_live(faith) and host.gateway_snapshot() == gateway,
         "The competing observations did not defer together")
  assert(faith_cues(false) == 0)
  local cursor = host.make_world_due()
  host.tick(0)
  assert(host.world_cursor() > cursor, "The world did not publish before the deferred pass")
  if expected == "terminal" then
    assert(host.terminal_publications() == 1 and host.gateway_replaced(), "Deferred gateway loss was not published")
    assert(not host.task_live(revelation) and not host.task_live(faith), "Terminal publication left tasks active")
    assert(faith_cues(false) == 0 and not host.modal() and host.diagnostic() == "",
           "Deferred service continued after terminal publication")
    return nil
  end

  assert(host.gateway_snapshot() == gateway, "A deferred Revelation reset escaped its selected order")
  if expected == "rejected" then
    assert(host.task_live(revelation) and host.task_live(faith) and faith_cues(false) == 0)
    assert(host.contains(host.diagnostic(), "Deferred campaign task dispatch failed"))
    host.tick(0)
    assert(host.task_live(revelation) and host.task_live(faith) and host.diagnostic() == "",
           "The rejected order ran again on the same session")
  else
    assert(not host.task_live(revelation) and not host.task_live(faith) and faith_cues(false) == 1)
    assert(host.modal() and host.diagnostic() == "", "The retired Revelation slot was not skipped")
  end
  return nil
end

local function faith_first()
  return deferred_campaign_order("purge")
end

local function duplicate_deferred()
  return deferred_campaign_order("rejected")
end

local function terminal_deferred()
  return deferred_campaign_order("terminal")
end

local function wrong_campaign_effect()
  if host.exists("okbutton 0 0 127.0.0.1") then
    click("okbutton 0 0 127.0.0.1")
    host.tick(1000)
  end
  host.set_speed(1)
  assert(host.install_program("Revelation", 2.5, 3, 10) ~= 0)
  local gateway = host.gateway_snapshot()
  local release = launch_campaign("Revelation")
  host.tick(deadline(11) - host.millis())
  assert(not host.task_live(release), "Rejected effect left a due task running")
  assert(host.gateway_snapshot() == gateway and not host.gateway_replaced(), "Rejected effect replaced the gateway")
  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "desktop.campaign-task-routing: Invalid campaign task route"), diagnostic)
  return nil
end

return {
  play = play,
  campaign_programs = campaign_programs,
  reload_devices = reload_devices,
  faith_first = faith_first,
  duplicate_deferred = duplicate_deferred,
  terminal_deferred = terminal_deferred,
  rejected_loss_toolbar = function() return gateway_loss_case("reject-toolbar") end,
  keep_status_on_loss = function() return gateway_loss_case("keep-status") end,
  close_status_on_loss = function() return gateway_loss_case("close-status") end,
  reject_loss_pane = function() return gateway_loss_case("reject-pane") end,
  close_loss_overlays = function() return gateway_loss_case("close-overlays") end,
  reopen_loss_overlays = function() return gateway_loss_case("reopen-overlays") end,
  reject_loss_overlay = function() return gateway_loss_case("reject-overlay") end,
  wrong_campaign_effect = wrong_campaign_effect,
}
