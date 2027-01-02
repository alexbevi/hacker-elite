-- SPDX-License-Identifier: GPL-3.0-or-later
local browser = (...).record_browser

local function create(site, id, submit, fields)
    local prefix = "hacker-elite:remote." .. site .. "."
    local social = site == "social-security"
    local function text(control, key, style, x, y, width, height)
        host.text(control, prefix .. key, style, x, y, width, height, "", "")
    end

    local function record(can_edit)
        host.surface(id .. "photo", 30, 130, 128, 160, "hover", prefix .. "record.photo.tooltip")
        local name_y = social and 145 or 130
        if social then text("ss_nametitle", "record.name", "button", 180, 130, 200, 15) end
        text(id .. "name", social and "record.loading" or "record.name", "clipped-text", 180, name_y, 200, 15)
        host.shape(id .. "nameborder", "text-frame", 180, name_y, 200, 15, "", "")
        for _, field in ipairs(fields) do
            local control = id .. field.control
            text(control .. "title", field.caption, "button", 180, field.y - 15, 200, 15)
            host.region(control, 180, field.y, 200, field.height, "edit", "")
            if field.slot then host.bind_editor(field.role, field.slot) end
            host.editor(field.role, control, social and "boxed" or "area")
        end
        host.inputs(social and prefix .. "record.loading" or "", id .. "name")
        if can_edit then browser.button(prefix, id .. "commit", "record.commit", "commit", 30, 335, 128) end
        browser.button(prefix, id .. "close", "record.done", "close", 30, 355, 128)
    end

    local function compose(page, address, initial, count, selected, changed, computer, can_edit)
        local search = page == "search"
        if not social then host.string_arg("computer", computer) end
        local title = host.format(prefix .. "title")
        host.text(search and "dialogscreen_maintitle" or id .. "maintitle",
            title, "title", 80, 60, 350, 25, "", "")
        text(search and "dialogscreen_subtitle" or id .. "subtitle",
            search and "search.subtitle" or "record.subtitle", "subtitle", 80, 80, 350, 20)
        if search then browser.search(prefix, submit, "Cancel 2 -1") else record(can_edit) end
        return "form"
    end

    local function handle(state, action, first, second, third)
        local next_page = browser.handle(state, action, first, second, third)
        if next_page then return next_page end
        if action == "value" then
            host.command("text", prefix .. "value")
        elseif action == "name-label" then
            host.command("label", id .. "name")
        elseif action == "feedback" and (first == "updated" or first == "denied" or first == "proxy") then
            host.command("notice", prefix .. first)
        elseif action == "commit" and state == "record" then
            host.command("commit", "")
        else
            return ""
        end
        return state
    end

    return { open = function() return "search" end, compose = compose, handle = handle }
end

return { create = create }
