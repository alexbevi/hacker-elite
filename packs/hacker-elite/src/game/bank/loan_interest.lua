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

local function notice_fields(address, account, interest, balance)
  host.notice_text("address", address)
  host.notice_bank("bank")
  host.notice_integer("account", account)
  host.notice_integer("interest", interest)
  host.notice_integer("loan", balance)
end

local function compose_legacy_notice(title, content, address, account, interest, balance)
  host.notice(title, content)
  notice_fields(address, account, interest, balance)
  return nil
end

local function charge_with_notice(index, interest)
  local balance = host.charge_account(index, interest)
  host.notice(subject, body, "selected")
  notice_fields(host.address(index), host.number(index), interest, balance)
end

local function evaluate(deadline)
  for index = 0, host.account_count() - 1 do
    local loan = host.loan(index)
    if loan > 0 then
      local interest = monthly_interest(loan, host.annual_rate(index))
      charge_with_notice(index, interest)
    end
  end

  host.schedule(deadline + month)
  return nil
end

return {
  initialize = initialize,
  evaluate = evaluate,
  compose_legacy_notice = compose_legacy_notice
}
