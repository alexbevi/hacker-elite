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
    local types = {"deleted", "generic", "action", "connection", "closed", "opened",
        "routed", "transfer-to", "transfer-from"}
    for i, name in ipairs(types) do
        host.editor_type(i - 2, ui .. "editor.type." .. name, name == "opened" or name == "routed")
    end
end

return window.create("software/log.tif", function()
    window.targetControls()
    host.tooltip("title", ui .. "title")
    host.tooltip("progress", ui .. "progress.tooltip")
    host.tooltip("close", ui .. "close.tooltip")
    for _, phase in ipairs({"target", "edit", "working", "finished"}) do
        local key = "status." .. phase
        host.caption(key, ui .. key, 0)
    end
    editor()
end, {opacity = -1, fit = false})
