-- SPDX-License-Identifier: GPL-3.0-or-later
return {assign=function(payment, status)
    if (status == 1 or status == 2) and host.account_count() > 0 then
        local amount = payment
        if status == 1 then amount = payment < 0 and -((-payment) // 2) or payment // 2 end
        host.pay(amount, "org.hackerelite.base:mail.payment.description")
    end
    host.links()
    host.codes()
    return nil
end}
