-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("academic", "hacker-elite:academic-records", "")
    host.test("social_security", "hacker-elite:social-security-records", "")
    return nil
end

local function check(label, prefix)
    local search = host.open()
    assert(search == "search" and host.transition(search, "commit") == "")
    local record = host.transition(search, "search")
    assert(record == "record")
    assert(host.transition(record, "name-label") == record)
    assert(host.command() == "label" and host.argument() == label)
    assert(host.transition(record, "commit") == record and host.command() == "commit")
    assert(host.select_page(record, "feedback", "proxy", "") == record)
    assert(host.command() == "notice" and host.argument() == prefix .. ".proxy")
    assert(host.transition(record, "escape") == "closed")
    return nil
end

local function academic()
    return check("academic_name", "hacker-elite:remote.academic")
end

local function social_security()
    return check("ss_name", "hacker-elite:remote.social-security")
end

return { cases = cases, academic = academic, social_security = social_security }
