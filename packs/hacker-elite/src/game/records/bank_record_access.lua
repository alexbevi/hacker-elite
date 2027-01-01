-- SPDX-License-Identifier: GPL-3.0-or-later
return {permits=function(operation, security, proxy_running)
    if operation ~= "commit" then return "access-denied" end
    if proxy_running then return "proxy-denied" end
    return "allowed"
end}
