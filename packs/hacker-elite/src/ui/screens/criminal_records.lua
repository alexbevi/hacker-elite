-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:remote.criminal."

local function label(id, key, style, x, y, width, height, action, tooltip)
    host.text(id, prefix .. key, style, x, y, width, height, action or "",
        tooltip and prefix .. key .. ".tooltip" or "")
end

local function button(id, key, action, x, y, width)
    label(id, key, "button", x, y, width, 15, action, true)
end

local function value(id, text, style, x, y, width, height)
    host.string_arg("value", text)
    host.text(id, host.format(prefix .. "value"), style, x, y, width, height, "", "")
end

local function search()
    host.shape("border1 0 0", "button", 120, 170, 260, 4, "", "")
    host.shape("border2 0 0", "button", 120, 266, 260, 4, "", "")
    host.shape("border3 0 0", "button", 120, 170, 4, 100, "", "")
    host.shape("border4 0 0", "button", 380, 170, 4, 100, "", "")
    host.region("name 0 0", 150, 200, 200, 15, "edit", prefix .. "search.tooltip")
    host.editor("query", "name 0 0", "text")
    host.inputs(prefix .. "search.placeholder", "OK 15 -1")
    button("OK 15 -1", "search.ok", "search", 150, 240, 80)
    button("Cancel 4 -1", "search.cancel", "close", 270, 240, 80)
end

local function record(can_edit, can_arrest)
    host.surface("criminal_photo", 30, 130, 128, 160, "", prefix .. "record.photo.tooltip")
    label("criminal_nametitle", "record.name", "button", 180, 130, 210, 15)
    value("criminal_name", " ", "clipped-title", 190, 146, 190, 38)
    host.shape("criminal_nameborder", "menu-frame", 180, 145, 210, 40, "", "")
    label("criminal_historytitle", "record.history", "button", 180, 200, 210, 15)
    host.fill("criminal_history_background", "Background", 180, 215, 210, 140, "", "")
    host.shape("criminal_history_border", "text-frame", 180, 215, 210, 140, "", "")
    value("criminal_history", "", "clipped-body", 180, 215, 210, 140)
    if can_edit then
        host.region("criminal_newconvictiontext", 180, 354, 180, 16, "edit",
            prefix .. "record.conviction.tooltip")
        host.editor("conviction", "criminal_newconvictiontext", "boxed")
        host.inputs("", "criminal_history")
        button("criminal_newconvictionadd", "record.add", "add", 360, 355, 30)
        button("criminal_clear", "record.clear", "clear", 30, 315, 128)
    end
    if can_arrest then button("criminal_arrest", "record.arrest", "arrest", 30, 335, 128) end
    button("criminal_close", "record.done", "close", 30, 355, 128)
end

local function compose(state, address, initial, count, selected, changed, page, computer, can_edit, can_arrest)
    local heading = page == "search" and "dialogscreen" or "criminalscreen"
    host.string_arg("computer", computer)
    host.text(heading .. "_maintitle", host.format(prefix .. "title"), "title", 80, 60, 350, 25, "", "")
    label(heading .. "_subtitle", page .. ".subtitle", "subtitle", 80, 80, 350, 20)
    if page == "search" then search() else record(can_edit, can_arrest) end
    return "form"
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

local feedback = {
    proxy = "proxy",
    denied = "denied",
    ["arrest-denied"] = "arrest.denied",
    ["arrest-allowed"] = "arrest.approved",
}

local function handle(state, action, first, second, third)
    if action == "scan-delay" then
        host.command("delay", "101")
    elseif action == "scan" and state == "record" then
        scan(first, second, third)
    elseif action == "photo" then
        host.command("image", "photos/image" .. first .. ".tif")
    elseif action == "value" then
        host.command("text", prefix .. "value")
    elseif action == "feedback" and feedback[first] then
        host.command("notice", prefix .. feedback[first])
    elseif action == "close" or action == "escape" then
        return "closed"
    elseif action == "search" and state == "search" then
        return "record"
    elseif state == "record" and (action == "add" or action == "clear" or action == "arrest") then
        host.command(action, "")
    else
        return ""
    end
    return state
end

return { open = function() return "search" end, compose = compose, handle = handle }
