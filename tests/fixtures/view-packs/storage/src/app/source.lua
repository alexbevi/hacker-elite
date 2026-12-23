-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    open = function()
        host.collection("operations")
        return "storage:storage"
    end,
    handle = function() return "" end,
    compose = function() return "other" end,
}
