-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:remote.help."
local pages = {
    [1] = { id = "main-menu" },
    [20] = { id = "root", options = {40, 21, 28, 35, 1} },
}

local function category(number, id, documents)
    local options = {}
    for _, item in ipairs(documents) do
        local child, name = item[1], item[2]
        pages[child] = { id = id .. "." .. name, parent = number }
        options[#options + 1] = child
    end
    options[#options + 1] = 20
    pages[number] = { id = id, options = options }
end

category(21, "connections", {
    {22, "introduction"}, {23, "bouncing"}, {24, "active-traces"}, {25, "passive-traces"},
    {26, "trace-tracking"}, {48, "active-tips"}, {27, "passive-tips"},
})
category(28, "gateways", {
    {29, "introduction"}, {30, "purpose"}, {31, "specifications"}, {32, "upgrading"},
})
category(35, "security", {
    {36, "introduction"}, {37, "proxy"}, {38, "firewall"}, {49, "monitor"},
    {50, "voice"}, {51, "elliptic-curve"},
})
category(40, "getting-started", {
    {41, "introduction"}, {42, "tools"}, {43, "connection"}, {44, "passwords"},
    {45, "files"}, {46, "tracks"}, {47, "missions"},
})

local function open()
    return "20"
end

local function handle(state, action, running)
    local page = assert(pages[tonumber(state)])
    if page.options then
        local target = page.options[tonumber(action)]
        if not target then return "" end
        if target ~= 1 then return tostring(target) end
        host.command("close", "")
    elseif action == "back" or action == "return" then
        if action == "back" or running then return tostring(page.parent) end
    elseif action == "mail" then
        host.command("document.mail", page.id)
    else
        return ""
    end
    return state
end

local function heading(kind, base, localized)
    local width = localized and 620 or 350
    host.text(kind .. "_maintitle", base .. "title", "title", 80, 60, width, 25, "", "")
    host.text(kind .. "_subtitle", base .. "subtitle", "subtitle", 80, 80, width, 20, "", "")
end

local function menu(page, base, address, localized)
    local rows = {}
    for i, target in ipairs(page.options) do
        local option = base .. "option." .. pages[target].id .. "."
        local label, tip = option .. "label", option .. "tooltip"
        localized = localized or host.localized(label) or host.localized(tip)
        rows[i] = { suffix = string.format(" %d %d %s", i - 1, target, address), label = label, tip = tip }
    end

    heading("menuscreen", base, localized)
    host.region("menuscreeninterface", 0, 0, 0, 0, "", "")
    for i, row in ipairs(rows) do
        local y = 30 * (i - 1)
        local duration = i * (1000 // #rows)
        local action = tostring(i)
        host.image("menuscreenimage" .. row.suffix,
            "menuscreenoption.tif", "menuscreenoption_h.tif", "menuscreenoption_c.tif",
            100, 130 + y, 16, 16, 85, action, row.tip)
        host.slide(-350, 120 + y, duration)
        host.text("menuscreentext" .. row.suffix, row.label, "option",
            140, 125 + y, localized and 560 or 300, 32, action, row.tip)
        host.slide(-300, 115 + y, duration)
    end
    return page.id == "root" and "root" or "menu"
end

local function footer(page, address, back, y, mail, localized)
    local function width(key, minimum)
        if not localized then return minimum end
        return math.max(minimum, host.width(key, 640, 20) + 20)
    end

    local backWidth = width(back, 80)
    local mailWidth = mail and width(prefix .. "mail.label", 100) or 0
    local offset = mail and mailWidth + 20 or 0
    local total = backWidth + offset
    assert(total <= 650, "Help footer exceeds its horizontal region")
    local left = math.max(50, math.min(700 - total, 320 - backWidth // 2 - offset))
    local id = "messagescreen_click " .. page.parent .. " " .. address
    host.text(id, back, "button", left + offset, y, backWidth, 20, "back", back)
    if mail then
        host.text("messagescreen_mailme", prefix .. "mail.label", "button",
            left, y, mailWidth, 20, "mail", prefix .. "mail.tooltip")
    end
end

local function document(page, base, address, localized)
    local body, back = base .. "body", base .. "return"
    local mail = host.allowed("document.mail", page.id)
    localized = localized or host.localized(body) or host.localized(back)
        or (mail and (host.localized(prefix .. "mail.label") or host.localized(prefix .. "mail.tooltip")))

    heading("messagescreen", base, localized)
    local width = localized and 640 or 400
    local height = localized and math.max(245, host.height(body, width, 480)) or 245
    host.text("messagescreen_message", body, "body", 50, 120, width, height, "", "")
    host.reveal(2000)
    footer(page, address, back, 120 + height + 5, mail, localized)
    return "document"
end

local function compose(state, address)
    local page = assert(pages[tonumber(state)])
    local base = prefix .. page.id .. "."
    local localized = host.localized(base .. "title") or host.localized(base .. "subtitle")
    if page.options then return menu(page, base, address, localized) end
    return document(page, base, address, localized)
end

return { open = open, handle = handle, compose = compose }
