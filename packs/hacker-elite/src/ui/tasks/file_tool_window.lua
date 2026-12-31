-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
    return ""
end

local prefixes = {
    ["file-copier"] = "filecopier_",
    ["file-deleter"] = "filedeleter_",
    decrypter = "decrypter_",
    defrag = "defrag_",
    ["log-deleter"] = "logdeleter_",
    ["log-undeleter"] = "logundeleter_",
    ["log-modifier"] = "logmodifier_",
}

local function control_ids(capability)
    local prefix = assert(prefixes[capability], "Unknown file tool capability")
    for _, role in ipairs({"title", "border", "progress", "close"}) do
        host.control_id(role, prefix .. role)
    end
end

local function editor_ids()
    host.editor_id("panel", "logmodifier_editor")
    host.editor_id("from", "logmodifier_fromip")
    host.editor_id("data", "logmodifier_data1")
    host.editor_id("type", "logmodifier_type")
    host.editor_id("submit", "logmodifier_commit")
end

local function create(icon, controls, style)
    local function compose(_, capability)
        controls()
        if capability then control_ids(capability) end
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

local function logTool(ui, phases, workCaption, updateProgress)
    local view = create("software/log.tif", function()
        if workCaption then
            host.work_captions()
            host.work_progress_policy()
        end
        targetControls()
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

return {create = create, targetControls = targetControls, logTool = logTool, control_ids = control_ids, editor_ids = editor_ids}
