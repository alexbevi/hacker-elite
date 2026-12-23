-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    open = function()
        host.collection("operations")
        return "greeting:greeting"
    end,
    handle = function() return "" end,
    compose = function() return "welcome" end,
}
