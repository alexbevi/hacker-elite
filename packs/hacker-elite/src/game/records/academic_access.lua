-- SPDX-License-Identifier: GPL-3.0-or-later
return {permits=function(operation, security, proxy_running)
    if security >= 3 then return "access-denied" end
    if operation == "commit" and proxy_running then return "proxy-denied" end
    return "allowed"
end}
