-- SPDX-License-Identifier: GPL-3.0-or-later
return {assign=function(payment, status)
    if status == 1 then
        local half = payment < 0 and -((-payment) // 2) or payment // 2
        host.pay(half, "hacker-elite:mail.payment.description")
    elseif status == 2 then
        host.pay(payment, "hacker-elite:mail.payment.description")
    end
    return nil
end}
