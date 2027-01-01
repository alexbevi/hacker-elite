-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  local hardware = "hud_hardware"
  local hint, next_button = host.control(hardware), host.control("tutorial_next 1")
  local task = host.task_id(0)
  local x = host.bounds(hardware, "x") + host.bounds(hardware, "w") // 2
  local y = host.bounds(hardware, "y") - 1
  local function blue(pixel)
    return (pixel & 255) > (pixel >> 16) + 50
  end
  assert(not blue(host.pixel(x, y)), "The bundled hint should be yellow")

  host.select_manifest("compact-cpu", "blue-halo")
  host.key("Shift+Alt+F5", false)
  assert(not host.modal() and blue(host.pixel(x, y)), "Reload did not restyle the active hint")

  host.select_manifest("compact-cpu", "invalid-halo")
  host.key("Shift+Alt+F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "outside supported range"), diagnostic)
  host.dismiss()
  assert(blue(host.pixel(x, y)), "Rejected reload lost the accepted hint")
  assert(host.control(hardware) == hint and host.control("tutorial_next 1") == next_button and host.task_id(0) == task)

  host.select_manifest("compact-cpu", "delayed-halo")
  host.key("Shift+Alt+F5", false)
  assert(not host.modal() and not blue(host.pixel(x, y)), "The replacement pulse should still be idle")
  host.tick(70)
  assert(blue(host.pixel(x, y)), "The replacement pulse did not rise at its declared time")

  host.select_manifest("compact-cpu", "invalid-pulse")
  host.key("Shift+Alt+F5", false)
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "pulse points must start at zero and strictly advance"), diagnostic)
  host.dismiss()
  assert(blue(host.pixel(x, y)), "Rejected pulse reload lost the accepted waveform")
  assert(host.control(hardware) == hint and host.control("tutorial_next 1") == next_button and host.task_id(0) == task)

  host.select_manifest("compact-cpu", "original")
  host.key("Shift+Alt+F5", false)
  assert(not host.modal() and not blue(host.pixel(x, y)))
  return nil
end

return { run = run }
