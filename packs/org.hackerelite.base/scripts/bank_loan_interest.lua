-- SPDX-License-Identifier: GPL-3.0-or-later
return {
  evaluate = function(loan, deadline)
    if loan > 0 then
      local rate = host.annual_rate()
      local principal = host.ext_integer(loan)
      if rate ~= 100 then
        principal = host.ext_mul(principal, host.ext_number(rate / 100.0))
      end
      local interest = host.ext_truncate(host.ext_div(principal, host.ext_integer(12)))
      host.charge(interest, "org.hackerelite.base:loan-interest.subject", "org.hackerelite.base:loan-interest.body")
    end
    host.schedule(deadline + 30 * 24 * 60 * 60)
    return nil
  end,
}
