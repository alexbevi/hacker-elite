-- SPDX-License-Identifier: GPL-3.0-or-later

local function verify(custom, first)
    local last = first and 2 or 1
    assert(host.log_count() == last and host.visible_owner(last) == "Current log")
    assert(host.matching_log_pair(last), "Log compaction separated a visible entry from its original")
    if first then
        assert(host.visible_owner(1) == "Log at age limit" and host.original_owner(1) == "Old log")
    end

    local expected = {}
    if not custom then
        table.insert(expected, "First report")
    end
    if first then
        table.insert(expected, "Report at age limit")
    end
    table.insert(expected, "Current report")
    assert(host.news_count() == #expected)
    for index, headline in ipairs(expected) do
        assert(host.headline(index) == headline, headline)
    end
    return nil
end

local function verify_registration()
    assert(host.inherited_effect(), "The replacement did not inherit the original registration")
    assert(host.registered_effect(), "Registered housekeeping changed cleanup or the saved successor")
    assert(host.reject_unregistered(), "An unregistered event published housekeeping")
    return nil
end

return { verify = verify, verify_registration = verify_registration }
