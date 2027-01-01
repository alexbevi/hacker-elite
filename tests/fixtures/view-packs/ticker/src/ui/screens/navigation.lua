-- SPDX-License-Identifier: GPL-3.0-or-later

local function open()
    return "quotes"
end

local function handle(state, action, detail, offset)
    if action == "apply" then
        host.command("filter", "14")
    elseif action == "reject" then
        host.command("filter", "99")
    elseif action == "inspect" then
        host.command("inspect", tostring(offset))
    elseif action == "list" then
        host.command("list", "0")
    end
    return state
end

local function button(id, label, x, y, action)
    host.text(id, "hacker-elite:stock-market." .. label, "button", x, y, 132, 24, action, "")
end

local function compose(state, address, initial, count, selected, changed, detail, offset)
    if detail then
        button("nav_list", "back", 100, 140, "list")
    else
        local matches = host.search(1, 3)
        host.region("nav_query", 100, 100, 220, 24, "edit", "")
        host.editor("filter", "nav_query", "boxed")
        host.inputs("", "nav_apply")
        button("nav_apply", "filter", 100, 140, "apply")
        button("nav_reject", "filter", 240, 140, "reject")
        if offset < matches then
            host.string_arg("name", host.company(offset))
            local label = host.format("hacker-elite:stock-market.detail")
            host.text("nav_quote", label, "clipped-row", 100, 180, 270, 26, "inspect", "")
        end
    end
    return "form"
end

return {open = open, handle = handle, compose = compose}
