-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(_, act, scene)
    assert(act == 1 and scene == 2)
    local companies = host.company_count()
    local reversed = host.company_index(1) == companies
    assert(companies > 1 and host.scene_person_count() > 1 and host.scene_computer_count() > 1)
    assert(host.agent_count() == 2 and host.location_count() > 1)

    if reversed then
        assert(host.scene_person_id(1) == 11)
        assert(host.scene_computer_text(1, "address") == "trace-target")
        assert(host.agent_name(1) == "Other owner")
        assert(host.location_address(1) == "trace-target")
    else
        assert(host.company_index(1) == 1)
        assert(host.scene_person_id(1) == 0)
        assert(host.scene_computer_text(1, "name") == "Fixture Public")
        assert(host.agent_name(1) == "Saved owner é")
        assert(host.location_address(1) == "127.0.0.1")
    end

    host.campaign_state_set("observatory-count", reversed and 2 or 1)
    return nil
end

return {run = run}
