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
  local kind = host.order_kind()
  local refunded = host.select_hardware_delivery("hacker-elite:hardware.market")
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
