-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_order()
    local company_count = host.company_index_count()
    local computer_count = host.computer_count()

    assert(company_count > 1 and computer_count > 1)
    for position = 1, company_count do
        assert(host.company_index(position) == company_count - position + 1)
    end
    for position = 1, computer_count do
        assert(host.computer_index(position) == computer_count - position + 1)
    end

    local actors = {"Ada", "Zed", "Other owner", "PLAYER", "Saved owner é",
        "internal@Fixture Company.net"}
    assert(host.person_count() == #actors)
    for position, name in ipairs(actors) do
        assert(host.person_name(position) == name)
    end
    return nil
end

local function declined()
    return "declined"
end

return {
    initialize = check_order,
    generate = check_order,
    next_deadline = function(date) return date + 43200 end,
    computer_hacked = declined,
    money_transferred = declined,
    file_completed = declined
}
