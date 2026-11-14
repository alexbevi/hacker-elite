-- SPDX-License-Identifier: GPL-3.0-or-later
return {
  initialize = function(now)
    local month = (now // 86400) // 30
    local next = (month * 30 + 23) * 86400
    if next < now then next = next + 30 * 86400 end
    return next
  end,
  evaluate = function(loan, deadline)
    if loan > 0 then
      local rate = host.annual_rate()
      local principal = host.ext_integer(loan)
      if rate ~= 100 then
        principal = host.ext_mul(principal, host.ext_number(rate / 100.0))
      end
      local interest = host.ext_truncate(host.ext_div(principal, host.ext_integer(12)))
      if interest > 5 then interest = 5 end
      host.charge(interest, "org.example.loan-interest:interest.subject", "org.example.loan-interest:interest.body")
    end
    host.schedule(deadline + 30 * 24 * 60 * 60)
    return nil
  end,
}
