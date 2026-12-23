-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    open = function()
        host.collection("codes")
        return "addressbook:addressbook"
    end,
    handle = function() return "" end,
    compose = function() return "none" end,
}
