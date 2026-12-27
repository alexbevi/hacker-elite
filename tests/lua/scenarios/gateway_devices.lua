-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
  host.mouse(id, false)
end

local function launch(program)
  click("hud_software")
  host.tick(600)
  host.point_at("hud_swmenu 2")
  host.tick(600)
  local row = host.find_control("hud_software ", program)
  assert(row ~= "", program .. " is absent from the Software menu")
  click(row)
  local task = host.task_instance(program)
  assert(task > 0 and task == host.selected_task(), program .. " did not launch")
  return " " .. task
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
  local id = "motionsensor_main" .. launch("Motion_Sensor")
  if custom then
    assert(not host.exists(id), "Deferred indicator appeared on launch")
    reopen()
  end
  local control = host.control(id)
  local area = custom and {x = 277, y = 35, w = 43, h = 7} or {x = 280, y = 20, w = 40, h = 5}
  bounds(id, area)
  assert(host.tooltip(id) == "Shows the status of the Motion Sensor on your gateway")
  reopen()
  assert(host.control(id) == control, "CPU reopen replaced the indicator")
  assert(host.rgb(area.x + 3, area.y + 2) == (custom and 0x204060 or 0x333333), "Unexpected idle color")

  host.set_speed(3)
  host.set_proximity(2)
  host.tick(150)
  assert(host.speed() == (custom and 2 or 1) and host.control(id) == control,
         "Motion change did not update the live sensor at the expected speed")
  local busy = custom and "Movement detected" or "There is more than one person near your gateway"
  assert(host.tooltip(id) == busy)
  assert(host.rgb(area.x + 3, area.y + 2) == (custom and 0x4080c0 or 0xff4d4d), "Unexpected busy color")
  click(id)
  assert(not host.exists(id) and host.task_instance("Motion_Sensor") == 0, "Indicator did not dismiss")
end

local function revealing(id, caption)
  local visible = host.caption(id)
  assert(#visible > 0 and #visible < #caption and caption:sub(1, #visible) == visible,
         "Unexpected caption reveal for " .. id)
end

local function confirmation(custom)
  local baseline = host.gateway_snapshot()
  local suffix = launch("Gateway_Nuke")
  local title = "gatenuke_title" .. suffix
  local control = host.control(title)
  local area = custom and {x = 66, y = 20, w = 116, h = 15} or {x = 40, y = 20, w = 107, h = 15}
  bounds(title, area)
  assert(host.caption(title) == (custom and "Confirm?" or "Nuke Gateway?"))
  reopen()
  assert(host.control(title) == control, "CPU reopen replaced the confirmation")

  click("gatenuke_yes" .. suffix)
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
  suffix = launch("Gateway_Nuke")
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
  assert(host.task_instance("Gateway_Nuke") == 0, "Missing-device confirmation did not close")
  host.set_device(device, true)
end

local function replacement(custom)
  local link = host.link_index("128.185.0.8")
  assert(link >= 0, "Missing Internal Services fixture link")
  click("linksscreen_link " .. link)
  for _ = 1, 15 do
    if not host.exists("dialler.number") then break end
    host.tick(110)
  end
  assert(host.connected(), "Fixture could not dial Internal Services")

  host.set_gateway_instance(7)
  local balance = host.balance()
  local old_files = {}
  for index = 1, host.file_entry_count() do
    local id = host.file_id(index)
    if id ~= 0 then old_files[#old_files + 1] = id end
  end
  local suffix = launch("Gateway_Nuke")
  click("gatenuke_yes" .. suffix)
  click("gatenuke_yes" .. suffix)
  assert(host.gateway_replaced() and host.gateway_number("instance") == 8 and host.balance() == balance
         and host.gateway_number("proximity") == 0, "Gateway replacement identity or balance changed")
  assert(not host.connected() and host.route_address(1) == "127.0.0.1" and host.route_address(2) == "",
         "Replacement Gateway kept a remote route")
  assert(host.gateway_number("devices") == 0 and host.gateway_number("upgrades") == 0
         and host.gateway_definition() == "Gateway ALPHA       ")
  assert(host.gateway_number("cpus") == 1 and host.gateway_number("cpu") == (custom and 80 or 60)
         and host.gateway_number("memory") == 24 and host.gateway_number("modem") == 1,
         "Replacement Gateway has unexpected hardware")
  assert(host.file_at(14) == "File_Copier" and host.file_at(15) == "File_Deleter" and host.file_at(17) == "Tutorial",
         "Replacement Gateway did not restore the starter files")
  for _, id in ipairs(old_files) do
    assert(not host.has_file(id), "Replacement reused an old file identity")
  end
  assert(host.task_instance("Gateway_Nuke") == 0 and not host.exists("hud_analyser") and not host.exists("hud_lanview"),
         "Replacement kept the old task or upgrade controls")
  assert(host.world_round_trips(), "Replacement Gateway state did not round trip")
  assert(host.diagnostic() == "", "Gateway driver reported a controller error")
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

return {play = play}
