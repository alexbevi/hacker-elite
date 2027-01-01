-- SPDX-License-Identifier: GPL-3.0-or-later
local calendar = (...).calendar
local prefix = "hacker-elite:remote.news."
local capacity = 10
local x, y, width, pitch = 24, 62, 611, 40
local dateWidth = 112
local subjectWidth = width - 20 - dateWidth

local function open()
    return "0"
end

local function handle(state, action, running, value, count)
    if action == "close" or action == "escape" then
        host.command("close", "")
    elseif action == "move" or action == "refresh" then
        local requested = action == "move" and value or tonumber(state)
        return tostring(math.max(0, math.min(requested, count - capacity)))
    elseif action == "read" then
        if value < 1 or value > capacity then return "" end
        host.command("select", tostring(tonumber(state) + value))
    else
        return ""
    end
    return state
end

local function layout()
    local bottom = y + capacity * pitch
    local articleY, articleHeight = bottom + 9, 158
    local exitWidth = (70 * (width - 16) + 195) // 390
    host.text("news_date", prefix .. "date", "button", x, y - 21, dateWidth - 2, 20, "", "")
    host.text("news_subject", prefix .. "subject", "button", x + dateWidth, y - 21, width - dateWidth, 20, "", "")
    host.text("news_exit", prefix .. "return", "button",
        x + width - exitWidth, articleY + articleHeight + 1, exitWidth, 15, "close", "")
    host.list("news_item_", x, y, width - 20, pitch, pitch - 3, capacity, "read")
    host.scrollbar("news_scroll", x + width - 15, y, capacity * pitch, "move",
        prefix .. "archive.up", prefix .. "archive.track", prefix .. "archive.down")
    host.document("news_details", x, articleY, width, articleHeight,
        prefix .. "scroll.up", prefix .. "scroll.track", prefix .. "scroll.down")
end

local function colors(index)
    if host.selected(index) then return "PanelHighlightB", "PanelHighlightA" end
    if index % 2 == 0 then return "DarkPanelB", "DarkPanelA" end
    return "DarkPanelA", "DarkPanelB"
end

local function row(slot, index)
    local headline = host.cell(index, "headline")
    if host.empty(headline) then headline = prefix .. "untitled" end
    local a, b = colors(index)
    host.row(slot, headline, a, b, "PanelHighlightBorder")
    host.line(host.date_cell(index, calendar.short), 0, 6, dateWidth, 18, 255)
    host.line(headline, dateWidth, 6, subjectWidth, 18, 255)
    local preview = host.firstLine(host.cell(index, "details"))
    if preview ~= "" then host.line(preview, dateWidth, 22, subjectWidth, 18, 175) end
end

local function compose(state, address, initial, count, selected, changed)
    if initial then layout() end
    local offset = tonumber(state)
    host.range(math.max(0, count), offset)
    for slot = 1, math.min(capacity, count - offset) do
        row(slot, offset + slot)
    end
    if changed then
        local body = host.cell(0, "details")
        host.display(body == "" and prefix .. "no-details" or body, 2000)
    elseif not selected then
        local message = ""
        if count < 0 then message = prefix .. "unknown"
        elseif count == 0 then message = prefix .. "empty" end
        host.display(message, 0)
    end
    return "list"
end

return { open = open, handle = handle, compose = compose }
