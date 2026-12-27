-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  local kind, amount, price = host.order_kind(), host.order_amount(), host.order_price()
  if host.hardware_warning() then
    host.warn_hardware_order(kind, amount, price)
  else
    host.install_hardware_order(kind, amount, price)
  end
  return nil
end

return { accepts = accepts, dispatch = dispatch }
