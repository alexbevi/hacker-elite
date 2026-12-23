-- SPDX-License-Identifier: GPL-3.0-or-later
local menus = {
    ["internal.menu"] = {view = "shortcuts:shortcuts", space = "read"},
    ["internal.admin"] = {view = "shortcuts:shortcuts", space = "audit", escape = "exit"},
    ["test.menu"] = {view = "hacker-elite:remote-menu", space = "files"},
    ["criminal.menu"] = {view = "hacker-elite:remote-menu", space = "records"},
    ["mainframe.menu"] = {view = "hacker-elite:remote-menu", space = "files"},
    ["lan-main-server.menu"] = {view = "hacker-elite:remote-menu", space = "files"},
    ["academic.menu"] = {view = "hacker-elite:remote-menu", space = "records"},
    ["social-security.menu"] = {view = "hacker-elite:remote-menu", space = "logs"},
    ["stock-market.menu"] = {view = "hacker-elite:remote-menu", space = "admin"},
    ["stock-market.admin"] = {view = "hacker-elite:remote-menu", space = "logs", escape = "exit"},
    ["company.menu"] = {view = "hacker-elite:remote-menu", space = "admin"},
    ["company.admin"] = {view = "hacker-elite:remote-menu", space = "logs", escape = "exit"},
}

local function open(route)
    host.collection("operations")
    return menus[route].view
end

local function handle(route, kind, key)
    if kind ~= "key" then return "" end
    if key == "Escape" then return menus[route].escape or "" end
    if key == "Space" then return menus[route].space end
    return ""
end

local function compose(route, role)
    assert(menus[route] and role == "form")
    return "main-menu"
end

return {open = open, handle = handle, compose = compose}
