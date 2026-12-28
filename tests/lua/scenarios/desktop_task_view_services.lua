-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("task_services_default", "en", "", "", "", 12345, false)
  host.scenario("task_services_cpu_first", "en", "task-services-cpu-first", "", "", 12345, false)
  host.scenario("task_services_invalid", "en", "task-services-invalid", "", "", 12345, false)
  return nil
end

local function run(name)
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
  host.set("speed", 0)
  host.activate(sensor)
  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  host.point_at("msgbox_close")
  assert(host.modal() and host.instance(program) == task and host.exists(row))
  assert(host.control(sensor) == control)

  host.dismiss()
  host.point_at("hud_sendmail")
  assert(host.instance(program) == 0 and not host.exists(sensor))
  assert(host.exists(row) == (name == "task_services_cpu_first"), "CPU rows refreshed out of order")
  host.point_at("hud_sendmail")
  assert(not host.exists(row) and host.exists("linksscreen_link 0") and host.diagnostic() == "")
  return nil
end

return {cases = cases, run = run}
