-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("task_input_default", "en", "", "", "", 12345, false)
  host.scenario("task_input_second", "en", "task-input-second", "", "", 12345, false)
  host.scenario("task_input_invalid", "en", "task-input-invalid", "", "", 12345, false)
  return nil
end

local function open_windows()
  host.install("IP_Probe", 10)
  local first = host.run_software("IP_Probe", 1)
  local second = host.run_software("IP_Probe", 1)
  assert(first > 0 and second > first, "Expected two independently running address tools")
  host.tick(1)
  for row = 0, 1 do
    host.activate("svb_priority " .. row)
    host.point_at("hud_sendmail")
  end
  return first, second
end

local function run(name)
  local first, second = open_windows()
  host.install("Revelation_Tracker", 10)
  local tracker = host.run_software("Revelation_Tracker", 1)
  assert(tracker > second, "Expected a separate read-only canvas window")
  host.tick(1)
  host.activate("svb_priority 2")
  host.point_at("hud_sendmail")
  assert(host.exists("revelation_tracker_title " .. tracker), host.diagnostic())

  local first_field = "ipprobe_display " .. first
  local second_field = "ipprobe_display " .. second
  assert(host.exists(first_field) and host.exists(second_field))
  host.interact("hover", first_field)
  host.text_input("missing")
  local first_text = host.caption(first_field)
  assert(first_text:sub(-7) == "missing", first_text .. ": " .. host.diagnostic())
  host.key("Return", false)
  if name == "task_input_invalid" then
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, "Repeated task input binding"), diagnostic)
    host.tick(1)
    assert(host.modal(), "The invalid order did not display an error")
    assert(host.caption(first_field) == first_text, ("%q"):format(host.caption(first_field)))
    assert(host.exists(second_field), "The invalid order retired a live window")
    return nil
  end

  local accepted = name == "task_input_default" and first_text .. "\n" or first_text
  assert(host.caption(first_field) == accepted)
  host.interact("hover", second_field)
  host.text_input("another address")
  local second_text = host.caption(second_field)
  assert(second_text:sub(-15) == "another address", second_text)
  host.key("Return", false)
  assert(host.caption(second_field) == second_text .. "\n")

  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  host.key("Return", false)
  host.mouse("ipprobe_go " .. second, false)
  host.tick(200)
  assert(host.modal(), "Task input dismissed the modal")
  assert(host.caption(second_field) == second_text .. "\n", ("%q"):format(host.caption(second_field)))
  host.dismiss()

  host.mouse("ipprobe_go " .. second, false)
  for _ = 1, 90 do
    host.tick(100)
    if host.caption(second_field) == "No computer at this address" then break end
  end
  assert(host.caption(second_field) == "No computer at this address", host.caption(second_field))
  assert(host.caption(first_field) == accepted and host.diagnostic() == "")

  host.focus_lost()
  for _, field in ipairs({first_field, second_field}) do
    local before = host.caption(field)
    host.interact("hover", field)
    host.text_input("ignored after focus loss")
    assert(host.caption(field) == before, "A task editor accepted text after the window lost focus")
  end
  return nil
end

return {cases = cases, run = run}
