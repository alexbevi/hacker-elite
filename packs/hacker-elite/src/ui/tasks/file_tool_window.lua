-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
    return ""
end

local function create(icon, controls, style)
    local function compose()
        controls()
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

local function logTool(ui, phases, workCaption, updateProgress)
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
            updateProgress(slot, previousCompleted, completed)
            return workCaption(version, previous, phase, outcome, slot, previousCursor, cursor, extent)
        end
    end
    return view
end

return {create = create, targetControls = targetControls, logTool = logTool}
