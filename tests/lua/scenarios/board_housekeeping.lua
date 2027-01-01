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

local function verify_log_selection()
    assert(host.public_log_count(false) == 2, "The default rule skipped a captured bank")
    assert(host.public_log_count(true) == 5, "The replacement aged the bank it skipped")
    assert(host.matches_selected_world(), "Log selection changed other housekeeping effects")
    return nil
end

local function verify_news_retention()
    for _, older in ipairs({false, true}) do
        host.retain("news", older, false)
        assert(host.retained_headlines() == "First report\nCurrent report\n")
        assert(host.matches_housekeeping("news", false), "News retention changed other effects or the saved queue")
        host.retain("news", older, true)
        assert(host.matches_housekeeping("news", true), "Rejected news removals changed the saved update")
    end
    return nil
end

local function verify_log_retention()
    for _, older in ipairs({false, true}) do
        host.retain("log", older, false)
        assert(host.retained_public_logs() == 5, "The saved update aged an unselected bank")
        assert(host.matches_housekeeping("log", false), "Log retention changed other effects or the saved queue")
        host.retain("log", older, true)
        assert(host.matches_housekeeping("log", true), "Rejected log selection changed the saved update")
    end
    return nil
end

local function verify_retention_selection()
    host.retain("both", false, false)
    assert(host.retained_headlines() == "First report\nCurrent report\n")
    assert(host.retained_public_logs() == 5)
    assert(host.matches_housekeeping("both", false), "Selection changed the saved queue or unrelated effects")

    host.retain("both", false, true)
    assert(host.matches_housekeeping("both", true), "Rejected news retention published the selected log cleanup")
    return nil
end

return {
    verify = verify,
    verify_registration = verify_registration,
    verify_log_selection = verify_log_selection,
    verify_news_retention = verify_news_retention,
    verify_log_retention = verify_log_retention,
    verify_retention_selection = verify_retention_selection,
}
