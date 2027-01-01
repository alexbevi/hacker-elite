-- SPDX-License-Identifier: GPL-3.0-or-later
local title = "hacker-elite:remote.help.gateways.title"
local news = "hacker-elite:remote.news."

local function open()
    return "preview"
end

local function handle(state, action)
    if action == "exit" then
        host.command("close", "")
    end
    return state
end

local function compose(state, address, initial, count)
    if initial == nil or initial then
        host.text("preview.exit", title, "button", 40, 90, 310, 80, "exit", "")
    end
    if initial == nil then
        return "root"
    end
    if initial then
        host.list("preview_", 44, 180, 450, 36, 32, 1, "")
        host.scrollbar("preview", 510, 180, 72, "",
            news .. "archive.up", news .. "archive.track", news .. "archive.down")
        host.document("article", 44, 260, 480, 180,
            news .. "scroll.up", news .. "scroll.track", news .. "scroll.down")
    end
    host.range(count, 0)
    host.row(1, title, "DarkPanelA", "DarkPanelB", "PanelHighlightBorder")
    local date = host.date_cell(1, "reload:story-date")
    assert(host.message_text(date) == "Filed 01:01, 8-4-2010")
    host.line(date, 0, 5, 145, 18, 255)
    host.line(title, 145, 5, 295, 18, 255)
    return "list"
end

return { open = open, handle = handle, compose = compose }
