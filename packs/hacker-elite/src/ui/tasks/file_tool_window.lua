-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
    return ""
end

local function create(icon, controls, style)
    local function compose()
        controls()
        if icon then
            host.sprite("icon", icon)
            host.sprite("close", "close.tif")
            host.sprite("close-hover", "close_h.tif")
            host.sprite("close-pressed", "close_c.tif")
            if style then
                for _, role in ipairs({"icon", "close", "close-hover", "close-pressed"}) do
                    host.sprite_style(role, style.opacity, style.fit)
                end
            end
        end
        return "window"
    end
    return {open = empty, compose = compose, handle = empty}
end

local function targetControls()
    host.control("title", 265, 450, 20, 15, "")
    host.control("border", 285, 450, 120, 15, "select")
    host.control("progress", 285, 450, 120, 13, "select")
    host.control("close", 405, 450, 13, 13, "close")
    host.move_offset("progress", 20, 1)
    host.move_offset("close", 140, 1)
end

return {create = create, targetControls = targetControls}
