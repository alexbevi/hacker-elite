-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local ui = "hacker-elite:log-modifier.ui."

local function editor()
    host.editor_panel(0, 18, 275, 122, 0x1c1e31, 0x30334b, 0x444867, 0xf0f1ff)
    host.editor_control("from", 82, 12, 176, 18)
    host.editor_control("data", 82, 38, 176, 18)
    host.editor_control("type", 82, 64, 176, 18)
    host.editor_control("submit", 176, 92, 82, 18)
    host.editor_label("from", 12, 25, 66, ui .. "editor.from")
    host.editor_label("details", 12, 51, 66, ui .. "editor.data")
    host.editor_label("to", 12, 51, 66, ui .. "editor.to")
    host.editor_label("type", 12, 77, 66, ui .. "editor.type")
    host.editor_label("type-value", 87, 77, 169, "")
    host.editor_label("submit", 182, 105, 75, ui .. "editor.commit")
    local types = {
        {-1, "deleted"}, {0, "generic"}, {1, "action"}, {2, "connection"}, {3, "closed"},
        {4, "opened", true}, {5, "routed", true}, {6, "transfer-to"}, {7, "transfer-from"},
    }
    for _, entry in ipairs(types) do
        local id, name, destination = table.unpack(entry)
        host.editor_type(id, ui .. "editor.type." .. name, destination == true)
    end
end

return window.create("software/log.tif", function()
    window.targetControls()
    host.tooltip("title", ui .. "title")
    host.tooltip("progress", ui .. "progress.tooltip")
    host.tooltip("close", ui .. "close.tooltip")
    local captions = {
        {"target", "status.target"}, {"editing", "status.edit"},
        {"working", "status.working"}, {"finished", "status.finished"},
    }
    for _, route in ipairs(captions) do
        local phase, recipe = table.unpack(route)
        host.caption(recipe, ui .. recipe, 0)
        host.caption_route(phase, recipe)
    end
    editor()
end, {opacity = -1, fit = false})
