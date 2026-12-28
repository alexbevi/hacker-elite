-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    open = function() return "ready" end,
    handle = function() return "" end,
    compose = function() error("Fixture rejects startup form composition") end,
}
