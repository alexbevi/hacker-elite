-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
    return ""
end

local function create(icon, controls)
    local function compose()
        controls()
        if icon then
            host.sprite("icon", icon)
            host.sprite("close", "close.tif")
            host.sprite("close-hover", "close_h.tif")
            host.sprite("close-pressed", "close_c.tif")
        end
        return "window"
    end
    return {open = empty, compose = compose, handle = empty}
end

return {create = create}
