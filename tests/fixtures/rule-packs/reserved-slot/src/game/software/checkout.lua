-- SPDX-License-Identifier: GPL-3.0-or-later
local function apply(offer, version, upgrade, first_fit, price)
  if upgrade ~= "" then
    host.grant(upgrade)
  elseif offer == "password-breaker" then
    host.place(12)
  else
    host.place(first_fit)
  end
  host.debit(price)
  return nil
end

return { apply = apply }
