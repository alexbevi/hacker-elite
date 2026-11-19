-- SPDX-License-Identifier: GPL-3.0-or-later
return {attempt=function(kind,data)
    if kind==6 then host.trace()
    elseif (kind==1 or kind==2) and data=="ALL" then
        host.establish()
        if kind==2 then host.format() end
        host.file_completed()
    elseif kind==7 then
        host.establish()
        host.transfer()
        host.money_completed()
    elseif kind==8 then
        host.establish()
        host.shutdown()
    end
    return true
end}
