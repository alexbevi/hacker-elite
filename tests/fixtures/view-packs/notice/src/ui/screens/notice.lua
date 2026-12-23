-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address, initial, count, selected, changed, remote, lost)
    assert(lost and count == 1)
    host.string_arg("system", host.item(1))
    local name = host.format("hacker-elite:desktop.gateway.disconnected.lost-system")
    host.text("changed-list", name, "body", 70, 180, 400, 200, "", "")
    host.text("hold", "hacker-elite:desktop.gateway.ok", "button", 240, 370, 80, 20, "hold", "")
    return "form"
end

return {
    open = function() return "preview" end,
    compose = compose,
    handle = function(page, action)
        assert(action == "hold")
        return page
    end,
}
