-- SPDX-License-Identifier: GPL-3.0-or-later
local function button(prefix, id, key, action, x, y, width)
    local caption = prefix .. key
    host.text(id, caption, "button", x, y, width, 15, action, caption .. ".tooltip")
end

local function search(prefix, submit, cancel)
    host.shape("border1 0 0", "button", 120, 170, 260, 4, "", "")
    host.shape("border2 0 0", "button", 120, 266, 260, 4, "", "")
    host.shape("border3 0 0", "button", 120, 170, 4, 100, "", "")
    host.shape("border4 0 0", "button", 380, 170, 4, 100, "", "")
    host.region("name 0 0", 150, 200, 200, 15, "edit", prefix .. "search.tooltip")
    host.editor("query", "name 0 0", "text")
    host.inputs(prefix .. "search.placeholder", submit)
    button(prefix, submit, "search.ok", "search", 150, 240, 80)
    button(prefix, cancel, "search.cancel", "close", 270, 240, 80)
end

local function lowercase_byte(byte)
    if byte >= 65 and byte <= 90 then return byte + 32 end
    return byte
end

local function matches(query, name)
    if #query ~= #name then return false end
    for i = 1, #query do
        if lowercase_byte(query:byte(i)) ~= lowercase_byte(name:byte(i)) then return false end
    end
    return true
end

local function scan(current, count, query)
    if current > 0 and matches(query, host.record_name(current)) then
        host.select_record(current, false)
        return
    end
    for ordinal = current + 1, count do
        local name = host.record_name(ordinal)
        if name ~= "admin" and name ~= "readwrite" and name ~= "readonly" then
            host.select_record(ordinal, true)
            return
        end
    end
    host.select_record(0, false)
end

local function handle(state, action, first, second, third)
    if action == "scan-delay" then
        host.command("delay", "101")
    elseif action == "scan" and state == "record" then
        scan(first, second, third)
    elseif action == "photo" then
        host.command("image", "photos/image" .. first .. ".tif")
    elseif action == "close" or action == "escape" then
        return "closed"
    elseif action == "search" and state == "search" then
        return "record"
    else
        return nil
    end
    return state
end

return { search = search, button = button, handle = handle }
