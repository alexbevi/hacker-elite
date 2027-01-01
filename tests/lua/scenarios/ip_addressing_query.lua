-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
    assert(host.value("/visibility/failed") == "false")
    assert(host.value("/visibility/display") == "2")
    assert(host.value("/visibility/showed_name") == "true")
    assert(host.value("/visibility/result_phase") == "true")
    assert(host.value("/visibility/visibility_only") == "true")

    assert(host.value("/probe/result_phase") == "true")
    assert(host.value("/probe/reported_match") == "true")
    assert(host.value("/probe/kept_input") == "true")
    assert(host.value("/probe/links_unchanged") == "true")
    assert(host.value("/probe/display") == "0")

    for _, case in ipairs({"duplicate", "incomplete", "script-error"}) do
        local path = "/" .. case
        assert(host.value(path .. "/failed") == "true", case)
        assert(host.value(path .. "/kept_input") == "true", case)
        assert(host.value(path .. "/task_active") == "false", case)
        assert(host.value(path .. "/world_unchanged") == "true", case)
        assert(host.value(path .. "/save_unchanged") == "true", case)
    end
    return nil
end

return {run = run}
