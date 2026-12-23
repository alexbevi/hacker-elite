-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:remote.bank-records."
local columns = {
    {key = "Name", label = "name"},
    {key = "Account Number", label = "account-number"},
    {key = "Password", label = "password"},
    {key = "Security", label = "security"},
}

local function open()
    return "records"
end

local function handle(state, action, running, ordinal, count)
    if action == "prev" and ordinal > 0 then
        host.command("browse", tostring(ordinal - 1))
    elseif action == "next" and ordinal + 1 < count then
        host.command("browse", tostring(ordinal + 1))
    elseif action == "commit" or action == "close" then
        host.command(action, "")
    else
        return ""
    end
    return state
end

local function heading(company, name)
    local title = company and "hacker-elite:remote.company.title" or "hacker-elite:public-service.bank.title"
    local subtitle = company and "hacker-elite:remote.company.records.subtitle" or prefix .. "subtitle"
    host.string_arg("company", name)
    host.text("recordscreen_maintitle", host.format(title), "title", 80, 60, 350, 25, "", "")
    host.text("recordscreen_subtitle", subtitle, "subtitle", 80, 80, 350, 20, "", "")
end

local function ordered_fields(count)
    local index, keys, rows = {}, {}, {}
    for i = 1, count do
        local key = host.value(i, "key", 0)
        index[key], keys[i] = i, key
    end
    for _, column in ipairs(columns) do
        if index[column.key] then
            rows[#rows + 1] = {index = index[column.key], label = prefix .. "field." .. column.label}
            index[column.key] = nil
        end
    end
    for i, key in ipairs(keys) do
        if index[key] then
            host.string_arg("value", key)
            rows[#rows + 1] = {index = i, label = host.format(prefix .. "value")}
        end
    end
    return rows
end

local function fields(count)
    local y = 150
    for slot, row in ipairs(ordered_fields(count)) do
        if y >= 768 then break end
        local height = math.min(15 * host.number(row.index, "lines"), 768 - y)
        local value = host.cell(row.index, prefix .. "value")
        host.text("recordscreen_title " .. (slot - 1), row.label, "wrapped-link", 20, y, 120, height, "", "")
        host.text("recordscreen_value " .. (slot - 1), value, "wrapped-link", 140, y, 300, height, "inspect", "")
        y = y + height + 5
    end
end

local function button(id, action, x, width)
    local key = prefix .. action
    host.text("recordscreen_" .. id, key, "button", x, 370, width, 20, action, key .. ".tooltip")
end

local function compose(state, address, initial, count, selected, changed, name, company)
    heading(company, name)
    fields(count)
    button("scrollleft", "prev", 20, 50)
    button("scrollright", "next", 75, 50)
    button("commit", "commit", 230, 80)
    button((company and "click 1 " or "click 16 ") .. address, "close", 320, 80)
    host.feedback("access", prefix .. "error.title", prefix .. "access.body")
    host.feedback("proxy", prefix .. "error.title", prefix .. "proxy.body")
    return "form"
end

return { open = open, handle = handle, compose = compose }
