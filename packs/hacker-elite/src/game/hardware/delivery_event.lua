-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local market = "hacker-elite:hardware.market."

local function notice(operation, category, outcome)
  operation(market .. "sender", market .. outcome .. ".subject",
    market .. outcome .. ".body", market .. category)
end

local function dispatch()
  local kind, amount, price = host.order_kind(), host.order_amount(), host.order_price()
  local refunded = host.prepare_hardware_delivery(kind, amount, price)
  if host.hardware_warning() then
    notice(host.warning_notice, kind, "warning")
  else
    local outcome = "installed"
    if refunded then
      outcome = kind == "security" and "security-refunded" or "refunded"
    end
    notice(host.installation_notice, kind, outcome)
  end
  host.complete_hardware_delivery()
  return nil
end

return { accepts = accepts, dispatch = dispatch }
