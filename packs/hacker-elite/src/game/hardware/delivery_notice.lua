-- SPDX-License-Identifier: GPL-3.0-or-later

local market = "hacker-elite:hardware.market."

local function describe(kind, warning, refunded)
  local outcome = "installed"
  if warning then
    outcome = "warning"
  elseif refunded then
    if host.partial_refund() then
      outcome = "partially-refunded"
    else
      outcome = kind == "security" and "security-refunded" or "refunded"
    end
  end
  host.notice("Uplink Corporation", market .. "sender", market .. outcome .. ".subject",
    market .. outcome .. ".body", market .. kind)
  return nil
end

return {describe = describe}
