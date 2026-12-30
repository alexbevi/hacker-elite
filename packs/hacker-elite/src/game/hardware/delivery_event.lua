-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  host.select_hardware_delivery("hacker-elite:hardware.market")
  host.default_hardware_notice()
  host.complete_hardware_delivery()
  return nil
end

return { accepts = accepts, dispatch = dispatch }
