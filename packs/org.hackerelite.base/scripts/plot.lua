-- SPDX-License-Identifier: GPL-3.0-or-later
local function execute(date, address, title, version)
    local executable = string.lower(title)
    if executable == "revelationtracer" then
        host.record_tracer()
        return nil
    end
    if executable ~= "faith" then return nil end
    local infection = host.infection_version()
    if infection < 0 then return nil end
    if infection > 0 and infection <= version then
        host.disinfect()
        return nil
    end
    local cutoff = math.max(33, math.floor((1 - (infection - version) * 0.5) * 100))
    if host.random(0, 99) <= cutoff and infection > 0 then host.disinfect() end
    return nil
end

return {
    initialize=function()
        host.revelation_version(0.2)
        host.schedule_scene_two(host.date(2010, 3, 25, host.random(0, 11)))
        return nil
    end,
    run=function() error("No plot scene rule selected") end,
    handle=function() return false end,
    recover=function() error("No plot recovery rule selected") end,
    observe=function() return nil end,
    execute=execute
}
