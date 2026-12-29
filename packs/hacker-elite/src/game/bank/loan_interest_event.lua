-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local successor = host.select_loan_interest("bank.loan-interest")
  host.settle_loan_interest()
  host.reschedule(successor)
  return nil
end

return { accepts = accepts, dispatch = dispatch }
