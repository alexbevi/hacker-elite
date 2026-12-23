-- SPDX-License-Identifier: GPL-3.0-or-later
local function initialize(next_id, date)
  -- The selected missions.generate provider populates the initial bank.
  host.bank()
  return nil
end

local function visible(rank, minimum)
  return rank >= minimum
end

local function pay_advance(payment, status)
  local description = "hacker-elite:mail.payment.description"
  if status == 1 then
    local half = payment < 0 and -((-payment) // 2) or payment // 2
    host.pay(half, description)
  elseif status == 2 then
    host.pay(payment, description)
  end
end

local function admit(rank, acceptance, kind, payment, status, contact, hacker)
  if acceptance == -1 then return "contact-required" end
  if kind == 6 and hacker == "PLAYER" then return "denied" end
  if rank < acceptance then return "insufficient-rating" end
  if (kind < 0 or kind > 8) and kind ~= 10 then return "unsupported" end
  pay_advance(payment, status)
  return "accepted"
end

return { initialize = initialize, visible = visible, admit = admit }
