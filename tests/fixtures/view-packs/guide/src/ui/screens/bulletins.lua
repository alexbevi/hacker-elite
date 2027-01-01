-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:remote.news."

local function open()
    return "0"
end

local function handle(state, action, running, value, count)
    if action == "return" then
        host.command("close", "")
    elseif action == "hidden" then
        host.command("select", tostring(tonumber(state) + 3))
    elseif action == "choose" then
        host.command("select", tostring(tonumber(state) + 3 - value))
    elseif action == "scroll" then
        return tostring(value)
    elseif action == "refresh" then
        return tostring(math.max(0, math.min(tonumber(state), count - 2)))
    else
        return ""
    end
    return state
end

local function compose(state, address, initial, count, selected, changed)
    if initial then
        host.text("bulletin.hidden", prefix .. "subject", "button", 44, 60, 200, 20, "hidden", "")
        host.list("bulletin_", 44, 92, 450, 36, 32, 2, "choose")
        host.scrollbar("bulletins", 510, 92, 72, "scroll",
            prefix .. "archive.up", prefix .. "archive.track", prefix .. "archive.down")
        host.document("story", 44, 180, 480, 180,
            prefix .. "scroll.up", prefix .. "scroll.track", prefix .. "scroll.down")
    end
    local offset = tonumber(state)
    host.range(count, offset)
    for slot = 1, 2 do
        local index = offset + 3 - slot
        local title = host.cell(index, "headline")
        assert(not host.empty(title), "reject empty headline")
        host.row(slot, title, "DarkPanelA", "DarkPanelB", "PanelHighlightBorder")
        host.line(host.cell(index, "date"), 0, 5, 112, 18, 255)
        host.line(title, 112, 5, 328, 18, 255)
    end
    if changed then
        host.display(host.cell(0, "headline"), 50)
    end
    if offset == 2 then
        host.display(prefix .. "unknown", 0)
        error("reject list after staging")
    end
    return "list"
end

return {open = open, handle = handle, compose = compose}
