-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
    return ""
end

local function binary32(value)
    return (string.unpack("f", string.pack("f", value)))
end

local function clampColor(value)
    return math.max(0.0, math.min(1.0, value))
end

local function progressColor(width, multiplier)
    local shade = binary32(width / 100) * multiplier
    return 0.0, clampColor(binary32(1.5 - shade)), clampColor(shade), 0.6
end

local function progressFills()
    for width = 0, 150 do
        local red, green, blue, alpha = progressColor(width, 1)
        host.progress_fill(width, red, green, blue, alpha, progressColor(width, 2))
    end
end

local function create(icon, controls, style)
    local function compose()
        controls()
        host.border("normal", 0.2, 0.2, 0.4, 0.3, 0.3, 0.5)
        host.border("hover", 0.2, 0.2, 0.5, 0.5, 0.5, 0.6)
        host.border("pressed", 0.5, 0.5, 0.6, 0.7, 0.7, 0.6)
        host.border_outline(0.3, 0.3, 0.7)
        progressFills()
        if icon then
            host.move_duration(1000)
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

local function logTool(ui, phases, workCaption)
    local view = create("software/log.tif", function()
        if workCaption then
            host.work_captions()
            host.work_progress_policy()
        end
        targetControls()
        host.version_tooltip("title", ui .. "title")
        host.tooltip("progress", ui .. "progress.tooltip")
        host.tooltip("close", ui .. "close.tooltip")
        for _, phase in ipairs(phases) do
            local key = "status." .. phase[1]
            host.caption(key, ui .. key, phase[2])
        end
    end, {opacity = -1, fit = false})
    if workCaption then
        function view.handle(version, previous, phase, outcome, slot, previousCursor, cursor, extent,
                             previousCompleted, required, completed)
            if slot >= 0 and completed ~= previousCompleted then host.update_progress() end
            return workCaption(version, previous, phase, outcome, slot, previousCursor, cursor, extent)
        end
    end
    return view
end

return {create = create, targetControls = targetControls, logTool = logTool}
