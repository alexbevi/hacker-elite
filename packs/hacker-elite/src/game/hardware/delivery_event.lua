-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local market = "hacker-elite:hardware.market."

local function dispatch()
  local kind, amount, price = host.order_kind(), host.order_amount(), host.order_price()
  if host.hardware_warning() then
    host.warning_notice(market .. "sender", market .. "warning.subject",
      market .. "warning.body", market .. kind)
    host.warn_hardware_order(kind, amount, price)
  else
    host.install_hardware_order(kind, amount, price)
  end
  return nil
end

return { accepts = accepts, dispatch = dispatch }
