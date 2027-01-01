-- SPDX-License-Identifier: GPL-3.0-or-later
local modules = ...
local browser = modules.record_browser
local calendar = modules.calendar
local prefix = "hacker-elite:remote.criminal."

local function label(id, key, style, x, y, width, height)
    host.text(id, prefix .. key, style, x, y, width, height, "", "")
end

local function value(id, text, style, x, y, width, height)
    host.string_arg("value", text)
    host.text(id, host.format(prefix .. "value"), style, x, y, width, height, "", "")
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
        browser.button(prefix, "criminal_newconvictionadd", "record.add", "add", 360, 355, 30)
        browser.button(prefix, "criminal_clear", "record.clear", "clear", 30, 315, 128)
    end
    if can_arrest then browser.button(prefix, "criminal_arrest", "record.arrest", "arrest", 30, 335, 128) end
    browser.button(prefix, "criminal_close", "record.done", "close", 30, 355, 128)
end

local function compose(page, address, initial, count, selected, changed, computer, can_edit, can_arrest)
    local heading = page == "search" and "dialogscreen" or "criminalscreen"
    host.string_arg("computer", computer)
    host.text(heading .. "_maintitle", host.format(prefix .. "title"), "title", 80, 60, 350, 25, "", "")
    label(heading .. "_subtitle", page .. ".subtitle", "subtitle", 80, 80, 350, 20)
    if page == "search" then browser.search(prefix, "OK 15 -1", "Cancel 4 -1")
    else record(can_edit, can_arrest) end
    return "form"
end

local feedback = {
    proxy = "proxy",
    denied = "denied",
    ["arrest-denied"] = "arrest.denied",
    ["arrest-allowed"] = "arrest.approved",
}

local function handle(state, action, first, second, third)
    local next_page = browser.handle(state, action, first, second, third)
    if next_page then return next_page end
    if action == "value" then
        host.command("text", prefix .. "value")
    elseif action == "name-label" then
        host.command("label", "criminal_name")
    elseif action == "feedback" and feedback[first] then
        if first == "arrest-allowed" then
            host.date_text(calendar.long, calendar.month_key(host.date_month()))
        end
        host.command("notice", prefix .. feedback[first])
    elseif state == "record" and (action == "add" or action == "clear" or action == "arrest") then
        host.command(action, "")
    else
        return ""
    end
    return state
end

return { open = function() return "search" end, compose = compose, handle = handle }
