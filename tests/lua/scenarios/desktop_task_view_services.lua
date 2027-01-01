-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("task_services_default", "en", "", "", "", 12345, false)
  host.scenario("task_services_cpu_first", "en", "task-services-cpu-first", "", "", 12345, false)
  host.scenario("task_services_invalid", "en", "task-services-invalid", "", "", 12345, false)
  host.scenario("task_services_reload", "en", "", "", "task-services-development", 12345, false)
  host.scenario("cpu_service_default", "en", "", "", "", 12345, false)
  host.scenario("cpu_service_legacy", "en", "cpu-service-legacy", "", "", 12345, false)
  host.scenario("cpu_service_no_reopen", "en", "cpu-service-no-reopen", "", "", 12345, false)
  host.scenario("cpu_service_invalid", "en", "cpu-service-invalid", "", "", 12345, false)
  return nil
end

local function taskServices(name)
  local diagnostic = host.diagnostic()
  if name == "task_services_invalid" then
    assert(host.contains(diagnostic, "Invalid Desktop task view service order"), diagnostic)
  else
    assert(diagnostic == "", diagnostic)
  end

  local program, row = "Motion_Sensor", "svb_priority 0"
  host.install_gateway_device("Gateway Motion Sensor")
  host.install(program, 2)
  local task = host.run_software(program, 1)
  assert(task > 0)
  local sensor = "motionsensor_main " .. task
  host.tick(1)
  host.activate(row)
  host.point_at("hud_sendmail")
  local control = host.control(sensor)

  host.mouse("okbutton 0 0 127.0.0.1", false)
  assert(host.exists("linksscreen_link 0") and host.control(sensor) == control)
  if name == "task_services_reload" then
    host.select_manifest("task-services-development", "cpu-first")
    host.key("Shift+Alt+F5", false)
    diagnostic = host.diagnostic()
    assert(diagnostic == "" and not host.modal() and host.control(sensor) == control, diagnostic)
    host.select_manifest("task-services-development", "invalid")
    host.key("Shift+Alt+F5", false)
    diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "desktop-task-view-services"), diagnostic)
    assert(host.control(sensor) == control and host.instance(program) == task)
    host.dismiss()
  end
  local cpu_first = name == "task_services_cpu_first" or name == "task_services_reload"
  host.set("speed", 0)
  host.activate(sensor)
  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  host.point_at("msgbox_close")
  assert(host.modal() and host.instance(program) == task and host.exists(row))
  assert(host.control(sensor) == control)

  host.dismiss()
  host.point_at("hud_sendmail")
  assert(host.instance(program) == 0 and not host.exists(sensor))
  assert(host.exists(row) == cpu_first, "CPU rows refreshed out of order")
  host.point_at("hud_sendmail")
  assert(not host.exists(row) and host.exists("linksscreen_link 0") and host.diagnostic() == "")

  host.install("IP_Probe", 10)
  local probe = host.run_software("IP_Probe", 1)
  assert(probe > 0)
  host.tick(1)
  host.activate(row)
  host.point_at("hud_sendmail")
  local close = "ipprobe_close " .. probe
  assert(host.exists(close))
  host.activate(close)
  host.point_at("hud_sendmail")
  assert(host.instance("IP_Probe") == 0 and not host.exists(close))
  assert(host.exists(row) == cpu_first, "CPU refreshed out of order for a canvas window")
  host.point_at("hud_sendmail")
  assert(not host.exists(row) and host.exists("linksscreen_link 0") and host.diagnostic() == "")
  return nil
end

local function cpuService(name)
  local diagnostic = host.diagnostic()
  if name == "cpu_service_invalid" then
    assert(host.contains(diagnostic, "Invalid Desktop CPU service order"), diagnostic)
  else
    assert(diagnostic == "", diagnostic)
  end

  local program, row = "Motion_Sensor", "svb_priority 0"
  host.tick(1)
  host.install_gateway_device("Gateway Motion Sensor")
  host.install(program, 2)
  local initial = host.run_software(program, 1)
  assert(initial > 0)
  host.tick(1)
  assert(host.exists(row) and not host.exists("motionsensor_main " .. initial))

  host.activate(row)
  host.remove_task(program)
  local replacement = host.run_software(program, 1)
  assert(replacement > 0 and replacement ~= initial)
  local sensor = "motionsensor_main " .. replacement
  host.point_at("hud_sendmail")
  assert(host.exists(row) and not host.exists(sensor), "Stale CPU request opened a replacement task")

  host.activate(row)
  host.point_at("hud_sendmail")
  assert(host.exists(sensor) == (name == "cpu_service_default" or name == "cpu_service_legacy"), "Wrong reopen action")
  assert(host.instance(program) == replacement and host.diagnostic() == "" and not host.modal())
  return nil
end

local function run(name)
  if name:sub(1, 12) == "cpu_service_" then return cpuService(name) end
  return taskServices(name)
end

return {cases = cases, run = run}
