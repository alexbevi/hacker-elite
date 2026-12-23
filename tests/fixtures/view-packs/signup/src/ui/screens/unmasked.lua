-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
    host.region("unmasked", 150, 118, 200, 20, "edit", "")
    host.editor("password", "unmasked", "text")
    return "form"
end

return { open = function() return "preview" end, handle = function() return "" end, compose = compose }
