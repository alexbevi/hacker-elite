-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
    host.tick(110)
    assert(host.diagnostic() == "")
end

local function browse(instance, mode, zebra_name)
    local function id(name)
        return "agent_directory_" .. name .. " " .. instance
    end
    local function cell(row, column)
        return host.caption(id("row " .. row .. " " .. column))
    end
    local function first_page()
        assert(cell(0, 0) == "Aardvark" and cell(0, 1) == "Speaker")
        assert(cell(1, 0) == "Agent" and cell(1, 1) == "Unavailable")
        assert(not host.exists(id("previous")))
    end

    first_page()
    local title = id("title")
    local x = mode == "agent-directory-view" and 335 or 285
    assert(host.bounds(title, "x") == x)
    assert(host.pixels(x, 142, 325, 25, "DefaultText") > 0)

    if mode == "agent-directory-view" then
        assert(not host.exists(id("row 2 0")) and host.bounds(id("next"), "x") == 435)
        local retired_next = host.control(id("next"))
        click(id("next"))
        assert(cell(0, 0) == "Zebra" and cell(0, 1) == zebra_name)
        assert(not host.exists(id("row 1 0")) and not host.exists(id("next")))
        host.activate_retired(retired_next)
        host.tick(110)
        assert(cell(0, 0) == "Zebra" and host.diagnostic() == "")
        click(id("previous"))
        first_page()
    elseif mode == "agent-directory-many" then
        assert(cell(2, 0) == "Zebra" and cell(2, 1) == "Unavailable")
        click(id("next"))
        assert(cell(0, 0) == "Zulu5" and cell(1, 1) == "Encrypted" and cell(2, 0) == "Zulu7")
        assert(not host.exists(id("row 3 0")) and not host.exists(id("next")))
        click(id("previous"))
        first_page()
    else
        assert(cell(2, 0) == "Zebra" and cell(2, 1) == zebra_name)
    end

    click(id("close"))
    assert(not host.exists(title) and not host.exists(id("panel")))
    return nil
end

return {browse = browse}
