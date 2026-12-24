-- SPDX-License-Identifier: GPL-3.0-or-later
local function click(x, y, expected)
    host.click(x, y)
    assert(host.take() == expected)
    assert(not host.failed())
end

local function fields(name, code)
    assert(host.caption("userid_name") == name)
    assert(host.caption("userid_code") == code)
end

local function select_agent()
    assert(host.rows("Agent", "Second", "Third"))
    assert(host.tab() == "userid_name")
    click(70, 485, "")
    fields("", "")
    assert(host.advance_fields(125))
    fields("Ag", "PA")
    host.type_text("x")
    fields("Agx", "PA")
    host.enter()
    assert(host.advance_fields(175))
    fields("Age", "PAS")
    assert(host.take() == "restore" and host.submitted() == "Agx")
    assert(not host.advance_fields(500))
    fields("Agent", "PASSWORD")
end

local function custom_selection()
    assert(host.rows("Agent", "Second", "Third"))
    click(610, 292, "")
    assert(not host.advance_fields(1000))
    fields("", "")

    click(610, 260, "")
    assert(host.advance_fields(150))
    fields("A", "M")
    click(610, 292, "")
    assert(host.rows("Changed", "Other", "Rejected"))
    host.click(610, 330)
    assert(host.failed() and host.take() == "")
    assert(not host.advance_fields(1000))
    fields("Agent", "MASK")
    click(610, 260, "")
    assert(not host.advance_fields(1000))
    fields("Agent", "MASK")
end

local function retirement()
    local function rejected(name, shown)
        assert(host.name(name))
        host.click(976, 488)
        assert(host.dialog() == "Impossible to remove '" .. shown .. "' from the roster.")
        host.press("msgbox_close")
    end
    rejected("", "")
    rejected("agent", "agent")
    rejected(string.rep("A", 300), string.rep("A", 255))
    local prefix = string.rep("A", 253)
    rejected(prefix .. "A\u{301}", prefix)

    assert(host.name("Agent"))
    host.click(900, 488)
    assert(host.dialog() == "Are you sure you want to remove 'Agent' from the roster?")
    host.press("msgbox_no")
    assert(host.take() == "" and not host.failed())
end

local function custom_retirement()
    assert(host.name("Agent-extra"))
    click(110, 110, "")
    host.click(72, 110)
    assert(host.caption("msgbox_title") == "New User")
    assert(host.dialog() == "Impossible to remove 'Agent' from the roster.")
    host.press("msgbox_close")
    fields("Agent-extra", "MASK")
    assert(host.name("Agent"))
    host.click(72, 560)
    host.press("msgbox_no")
    assert(host.name("Agent-extra"))
    host.click(72, 560)
    assert(host.failed())

    assert(host.name("Missing"))
    click(72, 110, "")
    host.click(72, 460)
    assert(host.failed())
    assert(host.name("Agent"))
    click(72, 460, "")
    host.enter()
    host.click(72, 510)
    assert(host.failed() and host.take() == "new-user")
end

local function original()
    assert(host.help(40) == "")
    assert(host.pixel(976, 448) == 0x323241)
    assert(host.hit(470, 485) == "userid_name")
    assert(host.hit(70, 505) == "username 1")
    select_agent()
    retirement()

    for _, x in ipairs({976, 900}) do
        host.set_tooltip("keep")
        click(x, 525, "options")
        assert(host.tooltip() == "keep")
        click(x, 448, "new-user")
        assert(host.tooltip() == "")
    end
    click(548, 554, "restore")
    host.enter()
    assert(host.take() == "restore")
    host.enter()
    click(976, 525, "options")
    assert(host.take() == "")
    host.set_tooltip("keep")
    click(976, 568, "exit")
    click(940, 567, "exit")
    assert(host.tooltip() == "keep")
end

local function replacement()
    assert(host.help(40) == "New User")
    assert(host.pixel(72, 60) == 0x5a465f)
    assert(host.pixel(238, 80) == 0x8000bf)
    assert(host.hit(240, 80) == "userid_name")
    assert(host.hit(610, 292) == "username 1")
    custom_selection()
    custom_retirement()
    click(976, 448, "")
    click(72, 60, "options")
    click(110, 60, "options")
    host.set_tooltip("keep")
    click(240, 160, "new-user")
    assert(host.tooltip() == "keep")
    host.enter()
    assert(host.take() == "new-user")

    assert(host.hit(72, 210) == "exitgame")
    click(72, 210, "")
    host.enter()
    host.click(72, 310)
    host.click(72, 210)
    assert(host.take() == "new-user" and host.tooltip() == "keep")
    assert(not host.failed())
    host.enter()
    host.click(72, 160)
    assert(host.failed())
    assert(host.take() == "new-user" and host.tooltip() == "keep")
    click(110, 160, "")
    host.click(72, 360)
    assert(host.failed() and host.take() == "" and host.tooltip() == "keep")
    click(110, 210, "options")
    click(72, 410, "exit")
end

local function without_storage(replaced)
    assert(host.name("Agent"))
    if replaced then
        host.click(72, 460)
        assert(host.failed())
    else
        host.click(976, 488)
        assert(host.caption("msgbox_title") == "Retirement unavailable")
        host.press("msgbox_close")
        assert(not host.failed())
    end
    assert(host.take() == "")
end

local function run(replaced, configured)
    if not configured then
        without_storage(replaced)
        return nil
    end
    assert(host.tab() == "userid_name")
    assert(host.tab() == "userid_code")
    if replaced then replacement() else original() end
    return nil
end

return {run = run}
