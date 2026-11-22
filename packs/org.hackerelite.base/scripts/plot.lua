-- SPDX-License-Identifier: GPL-3.0-or-later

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
    execute=function() return nil end
}
