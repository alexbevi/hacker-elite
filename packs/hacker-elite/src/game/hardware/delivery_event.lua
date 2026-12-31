-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local effects = (...).hardware_delivery_effects

local function dispatch()
  effects.deliver(function() host.select_hardware_delivery("hacker-elite:hardware.market") end,
                  host.default_hardware_notice, host.complete_hardware_delivery)
  return nil
end

return { accepts = accepts, dispatch = dispatch }
