-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_scene(path, act, scene, date, sequence)
    for field, value in pairs({act = act, scene = scene, date = date, sequence = sequence}) do
        assert(tonumber(host.value(path .. "/" .. field)) == value, path .. "/" .. field)
    end
end

local function check_ordinary_events(queue)
    local saved = "/saved_queue/events"
    local current = queue .. "/events"
    local ordinary = 0
    for slot = 0, host.size(saved) - 1 do
        local path = saved .. "/" .. slot
        if host.value(path .. "/pack/name") ~= "plot-scene" then
            assert(host.equal(path, current .. "/" .. ordinary), path)
            ordinary = ordinary + 1
        end
    end
    assert(host.size(current) == ordinary)
    assert(host.equal(queue .. "/next_sequence", "/saved_queue/next_sequence"))
end

local function run()
    local deadline = tonumber(host.value("/deadline"))
    for _, variant in ipairs({"without-scenes", "dormant-admission"}) do
        local path = "/" .. variant
        local restored = path .. "/restored_queue"
        local retained = restored .. "/pending_plots"
        assert(host.size(retained) == 2, path)
        check_scene(retained .. "/0", 1, 2, deadline + 1, 1)
        check_scene(retained .. "/1", 9, 1, deadline + 890, 3)
        check_ordinary_events(restored)
        assert(host.equal(retained, path .. "/updated_queue/pending_plots"), path)
        assert(host.value(path .. "/phase_unchanged") == "true", path)
        assert(host.value(path .. "/save_unchanged") == "true", path)
    end
    assert(host.value("/forced_rejected") == "true")
    assert(host.value("/rejected_queue_unchanged") == "true")
    assert(host.value("/rejected_save_unchanged") == "true")
    return nil
end

return {run = run}
