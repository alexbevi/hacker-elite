-- SPDX-License-Identifier: GPL-3.0-or-later

local function recovered(pack, role)
    assert(host.restore(pack), pack .. " failed to reopen the checkpoint")
    assert(host.role() == role, pack .. " resolved the notice to the wrong role")
    assert(host.same_state() and host.same_save(), pack .. " changed other saved world facts")
end

local function run()
    recovered("default", "ocp-notice")
    recovered("notice-priority", "sjgames-notice")
    for _, pack in ipairs({"notice-duplicate", "notice-foreign"}) do
        assert(not host.restore(pack), pack .. " accepted invalid role recovery")
        assert(host.same_save(), pack .. " changed the checkpoint")
    end
    return nil
end

return {run = run}
