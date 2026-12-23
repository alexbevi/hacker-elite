-- SPDX-License-Identifier: GPL-3.0-or-later
return {assign=function(payment, status)
    if status == 1 then
        local half = payment < 0 and -((-payment) // 2) or payment // 2
        host.pay(half, "org.hackerelite.base:mail.payment.description")
    elseif status == 2 then
        host.pay(payment, "org.hackerelite.base:mail.payment.description")
    end
    return nil
end}
