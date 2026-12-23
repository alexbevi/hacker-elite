-- SPDX-License-Identifier: GPL-3.0-or-later
local function apply(offer, version, upgrade, first_fit, price)
  if upgrade == "" then
    host.place(first_fit)
  else
    host.grant(upgrade)
  end
  host.debit(price)
  return nil
end

return { apply = apply }
