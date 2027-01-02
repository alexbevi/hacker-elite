-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local effects = (...).hardware_delivery_effects

local function dispatch()
  effects.deliver(function() host.select_hardware_delivery("hacker-elite:hardware.market") end,
                  function() host.select_hardware_notice("hardware.delivery-notice") end,
                  host.complete_hardware_delivery)
  return nil
end

return { accepts = accepts, dispatch = dispatch }
