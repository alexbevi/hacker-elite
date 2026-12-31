-- SPDX-License-Identifier: GPL-3.0-or-later

local day = 86400
local month = 30 * day
local subject = "hacker-elite:loan-interest.subject"
local body = "hacker-elite:loan-interest.body"

local function monthly_interest(loan, rate)
  local principal = host.ext_integer(loan)
  if rate ~= 100 then
    principal = host.ext_mul(principal, host.ext_number(rate / 100.0))
  end
  return host.ext_truncate(host.ext_div(principal, host.ext_integer(12)))
end

local function initialize(now)
  local deadline = (now // month) * month + 23 * day
  if deadline < now then
    deadline = deadline + month
  end
  return deadline
end

local function charge_with_notice(index, loan, interest)
  local balance = ((loan + interest + 0x80000000) & 0xffffffff) - 0x80000000
  host.set_loan_after_interest(index, interest, balance)
  local sender = host.has_computer_name(index) and "saved" or "initializer"
  host.notice(subject, body, sender)
  host.notice_text("address", host.address(index))
  host.notice_bank("bank")
  host.notice_integer("account", host.number(index))
  host.notice_integer("interest", interest)
  host.notice_integer("loan", balance)
end

local function evaluate(deadline)
  for index = 0, host.account_count() - 1 do
    local loan = host.loan(index)
    if loan > 0 then
      local interest = monthly_interest(loan, host.annual_rate(index))
      charge_with_notice(index, loan, interest)
    end
  end

  host.schedule(deadline + month)
  return nil
end

return {
  initialize = initialize,
  evaluate = evaluate
}
