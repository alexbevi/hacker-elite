-- SPDX-License-Identifier: GPL-3.0-or-later

local function bundled()
  local task = host.selected()
  assert(task ~= 0)
  host.secondary_release(true)
  assert(host.selected() == task and not host.reported())

  host.speed(0)
  host.secondary_release(false)
  assert(host.selected() == task and not host.reported())

  host.speed(1)
  host.secondary_release(false)
  assert(host.selected() == 0 and not host.reported())
  return nil
end

local function replacement()
  local task = host.selected()
  assert(task ~= 0)
  host.secondary_release(false)
  assert(host.selected() == task and not host.reported())

  host.speed(3)
  host.secondary_release(true)
  assert(host.selected() == task and not host.reported() and not host.modal())
  host.secondary_release(false)
  assert(host.selected() == task and host.reported() and host.modal())
  return nil
end

return { bundled = bundled, replacement = replacement }
