-- SPDX-License-Identifier: GPL-3.0-or-later

local function close()
  local button = host.close_id()
  local survivor = host.survivor_id()
  local survivor_control = host.control(survivor)
  local initial = host.control(button)

  host.mouse(button, true)
  host.mouse(button, false)
  assert(host.diagnostic() == "")
  if host.keep_open() then
    assert(host.task_present() and host.control(button) == initial and host.exists("svb_priority 1"), button)
  else
    assert(not host.task_present() and not host.exists(button) and not host.exists("svb_priority 1"), button)
  end
  assert(host.survivor_present() and host.control(survivor) == survivor_control)
  return nil
end

return {close = close}
