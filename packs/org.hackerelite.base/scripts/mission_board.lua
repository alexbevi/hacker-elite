-- SPDX-License-Identifier: GPL-3.0-or-later
-- World-aware initial jobs belong to the selected missions.generate provider.
return {
  initialize = function(next_id, date) host.bank(); return nil end,
  visible = function(rank, minimum) return rank >= minimum end,
  admit = function(rank, acceptance, kind, payment, status, contact, hacker)
    if acceptance == -1 then return "contact-required" end
    if kind == 6 and hacker == "PLAYER" then return "denied" end
    if rank < acceptance then return "insufficient-rating" end
    if kind ~= 1 and kind ~= 2 and kind ~= 3 and kind ~= 4 and kind ~= 6 and kind ~= 7 and kind ~= 8 and kind ~= 10 then return "unsupported" end
    if status == 1 then
      local half = payment < 0 and -((-payment) // 2) or payment // 2
      host.pay(half, "org.hackerelite.base:mail.payment.description")
    elseif status == 2 then
      host.pay(payment, "org.hackerelite.base:mail.payment.description")
    end
    return "accepted"
  end,
}
