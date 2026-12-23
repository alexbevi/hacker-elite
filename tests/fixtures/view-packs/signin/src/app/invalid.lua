-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    open = function()
        host.collection("operations")
        return "signin:signin"
    end,
    handle = function() return "" end,
    compose = function() return "user-id" end,
}
