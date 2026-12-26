-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:agent-directory.ui."
local page_size = 8
local columns = {
    { name = "handle", x = 285, width = 180 },
    { name = "identity", x = 477, width = 230 },
}

local function label(id, name, x, y, width, height, action)
    host.text(id(name), key .. name, "button", x, y, width, height, action or "", "")
end

local function draw_row(id, slot, index)
    local identity = host.encrypted(index) and "encrypted" or "concealed"
    for col, column in ipairs(columns) do
        local fallback = column.name == "identity" and identity or "concealed"
        host.text(id("row " .. slot .. " " .. (col - 1)), host.cell(index, column.name, key .. fallback),
            "clipped-text", column.x, 196 + slot * 22, column.width, 22, "", "")
    end
end

local function compose(state, count, instance)
    local function id(name)
        return "agent_directory_" .. name .. " " .. instance
    end

    local offset = tonumber(state)
    host.shape(id("panel"), "flat-panel", 270, 136, 460, 270, "", "")
    label(id, "title", 285, 142, 325, 25)
    for _, column in ipairs(columns) do
        label(id, column.name, column.x, 170, column.width, 22)
    end
    if offset > 0 then label(id, "previous", 285, 374, 112, 24, "previous") end
    if offset + page_size < count then label(id, "next", 411, 374, 112, 24, "next") end
    label(id, "close", 599, 374, 108, 24, "close")

    for slot = 0, math.min(page_size, count - offset) - 1 do
        draw_row(id, slot, offset + slot + 1)
    end
    return "window"
end

local function handle(state, action, count)
    local offset = tonumber(state)
    if action == "previous" and offset > 0 then
        return tostring(math.max(0, offset - page_size))
    elseif action == "next" and offset + page_size < count then
        return tostring(offset + page_size)
    elseif action == "close" then
        host.command("close", "")
    end
    return state
end

return {open = function() return "0" end, compose = compose, handle = handle}
