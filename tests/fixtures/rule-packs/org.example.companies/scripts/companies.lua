-- SPDX-License-Identifier: GPL-3.0-or-later
return {initialize=function()
    host.world()
    local names = {"Scripted Research", "Lua Systems"}
    for i, name in ipairs(names) do
        local public, internal = "192.1.1." .. i, "192.2.1." .. i
        local prefix = "org.hackerelite.base:world."
        host.company(name, "mail@" .. name, public, 2, 3, -4, 5, false)
        host.computer(public, name .. " Public", name, prefix .. "computer.public", prefix .. "company.name",
            10 + i * 10, 10, true, 1, false, 1, -1, 0, 0, true, true)
        host.computer(internal, name .. " Internal", name, prefix .. "computer.internal", prefix .. "company.name",
            10 + i * 10, 20, false, 0, true, 2, 7, 3, 12, true, false)
        host.system(internal, 4, 1, true)
        host.account(internal, "admin", "fixture-password", 1)
        host.bank(internal, 16)
    end
    return nil
end}
