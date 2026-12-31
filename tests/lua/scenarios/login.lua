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

local function caption_visible(y, background)
    for x = 494, 530, 2 do
        if host.pixel(x, y) ~= background then return true end
    end
    return false
end

local function loading()
    local background = 0x0c121c
    host.loading("loading/kris.tif\r\nloading/test.tif\r\n")
    assert(host.pixel(512, 384) == 0x1ba25b)
    assert(host.pixel(4, 711) == 0x1ba25b)
    assert(host.pixel(4, 712) == background)
    assert(caption_visible(738, background))
    host.loading(string.rep("loading/test.tif ", 256))
    assert(host.pixel(512, 384) == 0x1ba25b)

    local function padded_list(size)
        local name = "loading/test.tif"
        -- The fixture writer adds a final newline.
        return string.rep(" ", size - #name - 1) .. name
    end
    host.loading(padded_list(65536))
    assert(host.pixel(512, 384) == 0x1ba25b)

    local unavailable = {
        "loading/kris.tif",
        "loading/missing.tif",
        "loading/broken.tif",
        string.rep("loading/test.tif ", 257),
        padded_list(65537),
        "",
    }
    for _, list in ipairs(unavailable) do
        host.loading(list)
        assert(host.pixel(512, 384) == background)
        assert(caption_visible(738, background))
    end
end

local function custom_loading()
    host.loading("loading/test.tif")
    assert(host.pixel(512, 384) == 0x0d131d)
    assert(host.pixel(150, 120) == 0xf100f1)
    assert(host.pixel(350, 220) == 0x0d131d)
    assert(host.pixel(4, 59) == 0x233445)
    assert(caption_visible(28, 0x233445))
    assert(host.pixel(4, 60) == 0x0d131d)
end

local function profile_feedback(replaced)
    assert(host.read_profile("Agent") == "unsupported_format")
    assert(host.diagnostic())
    if replaced then
        assert(host.caption("msgbox_title") == "New User")
        assert(host.dialog() == "Proceed")
        assert(host.read_profile("") == "invalid_name")
        assert(host.diagnostic())
        assert(host.dialog() == "Check the enabled content packs, then restart the game.")
        assert(host.failed())
    else
        assert(host.caption("msgbox_title") == "Unable to load agent")
        assert(host.dialog() == "This profile format is not supported.")
        assert(host.read_profile("Missing") == "io_error")
        assert(host.dialog() == "The agent profile or completion record could not be read.")
        host.press("msgbox_close")
    end
    assert(host.take() == "" and not host.failed())
end

local function original()
    loading()
    host.draw()
    assert(host.help(40) == "")
    assert(host.pixel(976, 448) == 0x323241)
    assert(host.hit(470, 485) == "userid_name")
    assert(host.hit(70, 505) == "username 1")
    select_agent()
    retirement()
    profile_feedback(false)
    fields("Agent", "PASSWORD")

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
    custom_loading()
    host.draw()
    assert(host.help(40) == "New User")
    assert(host.pixel(72, 60) == 0x5a465f)
    assert(host.pixel(238, 80) == 0x8000bf)
    assert(host.hit(240, 80) == "userid_name")
    assert(host.hit(610, 292) == "username 1")
    custom_selection()
    custom_retirement()
    profile_feedback(true)
    fields("Agent", "MASK")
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
        assert(host.read_profile("Missing") == "io_error")
        assert(host.failed())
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

local function reload()
    host.tick()
    assert(host.redraw() and host.wait_timeout() == 16)
    assert(host.row_pixel("username 0", 1, 1) == 0x1a334d)
    host.key("Tab")
    host.type_text("Draft")
    host.key("Tab")
    host.type_text("abc")
    assert(host.focus() == "userid_code" and host.text_active())

    host.remember("userid_code")
    host.mouse("exitgame", true)
    host.edit()
    host.key("F5")
    assert(not host.dialog() and not host.same("userid_code"))
    assert(host.caption("userid_name") == "Draft" and host.caption("userid_code") == "abc")
    assert(host.focus() == "userid_code" and host.text_active())
    assert(host.x("username 0") == 66 and host.tooltip("username 0") == "Reloaded roster tip")
    assert(host.row_pixel("username 0", 1, 1) == 0x8000bf)
    host.tick()
    assert(not host.redraw() and host.wait_timeout() == 7)
    host.mouse("exitgame", false)
    assert(not host.closed())
    host.key("F12")
    assert(not host.closed())
    host.type_text("d")
    assert(host.caption("userid_code") == "abcd")

    host.highlight("username 0")
    assert(host.caption("username 0") == "Agent")
    assert(host.row_pixel("username 0", 0, 0) == 0xff4000)
    host.add_profile()
    host.key("F5")
    assert(host.focus() == "username 1" and host.caption("username 1") == "Agent")
    host.tick()

    host.remember("userid_code")
    host.key("Tab")
    local focus = host.focus()
    host.break_layout()
    host.key("F5")
    assert(host.dialog() and host.same("userid_code"))
    assert(host.focus() == focus and host.caption("userid_name") == "Draft")
    assert(host.caption("userid_code") == "abcd" and host.x("username 0") == 66)
    host.mouse("msgbox_close", false)
    assert(not host.dialog())

    host.break_input()
    host.key("F5")
    assert(host.dialog() and host.same("userid_code"))
    assert(host.focus() == focus and host.caption("userid_name") == "Draft")
    assert(host.caption("userid_code") == "abcd" and host.x("username 0") == 66)
    host.mouse("msgbox_close", false)
    assert(not host.dialog())
    host.break_timing()
    host.key("F5")
    assert(host.dialog() and host.same("userid_code") and host.wait_timeout() == 7)
    assert(host.focus() == focus and host.caption("userid_name") == "Draft")
    assert(host.caption("userid_code") == "abcd" and not host.redraw())
    host.mouse("msgbox_close", false)
    assert(not host.dialog())
    host.tick()
    host.key("F9")
    assert(not host.closed())
    host.key("F8")
    assert(host.closed())
    return nil
end

local function click_control(control)
    host.mouse(control, true)
    host.mouse(control, false)
end

local function standalone()
    host.key("Tab")
    host.type_text("Draft agent")
    host.key("Tab")
    host.type_text("draft code")
    host.key("F5")
    assert(not host.dialog() and host.focus() == "userid_code" and host.text_active())
    host.remember("userid_code")
    click_control("blocked_briefing")
    assert(host.screen() == "login" and host.dialog() and host.same("userid_code"))
    assert(host.focus() == "userid_code" and host.caption("userid_name") == "Draft agent")
    assert(host.caption("userid_code") == "draft code")
    click_control("msgbox_close")
    host.type_text("!")
    assert(host.caption("userid_code") == "draft code!" and host.text_active())

    click_control("briefing")
    assert(host.screen() == "briefing" and not host.text_active())
    click_control("leave")
    assert(host.screen() == "login" and host.caption("userid_name") == "")
    assert(host.caption("userid_code") == "" and not host.same("userid_code"))
    return nil
end

local function key_policy()
    host.window_focus(true)
    host.key("Tab")
    host.type_text("Agent")
    host.key("Tab")
    host.type_text("draft")
    host.key("Keypad Enter")
    assert(host.dialog() and host.caption("msgbox_title") == "Unable to load agent")
    click_control("msgbox_close")
    click_control("userid_code")
    host.remember("userid_code")
    local default = [[host.bind_key("Return", submit)
    host.bind_key("Keypad Enter", submit)]]
    local replacement = [[host.bind_return("", "settings")
    host.bind_key("F7", "settings")]]
    host.edit_login_layout(default, replacement)
    host.key("F5")
    assert(not host.dialog() and not host.same("userid_code") and host.focus() == "userid_code")
    fields("Agent", "draft")

    host.remember("userid_code")
    host.edit_login_layout(default, replacement .. '\n    host.bind_key("Return", "settings")')
    host.key("F5")
    assert(host.dialog() and host.same("userid_code"))
    click_control("msgbox_close")
    host.key("Return")
    assert(host.screen() == "login" and not host.dialog())

    click_control("userid_code")
    host.compose("typing")
    host.key("F7")
    host.key("Keypad Enter")
    assert(host.screen() == "login" and not host.dialog())
    host.key("Escape")
    fields("Agent", "draft")
    host.window_focus(false)
    host.key("F7")
    host.key("Keypad Enter")
    assert(host.screen() == "login")
    host.window_focus(true)
    host.key("Keypad Enter")
    assert(host.screen() == "login.options")
    click_control("options.cancel")
    assert(host.screen() == "login")
    fields("Agent", "draft")
    host.key("F7")
    assert(host.screen() == "login.options")
    click_control("options.cancel")
    click_control("userid_proceed")
    assert(host.dialog() and host.caption("msgbox_title") == "Unable to load agent")
    return nil
end

local function foreground_reload()
    click_control("options")
    assert(host.screen() == "login.options")
    click_control("options.cancel")
    assert(host.screen() == "login")

    host.remember("userid_code")
    host.edit_foreground([[return {order = function()
        return "login menu terminal desktop boot connection loading public"
    end}]])
    host.key("F5")
    assert(not host.dialog() and not host.same("userid_code"))

    host.remember("userid_code")
    host.edit_foreground([[return {order = function()
        return "menu terminal desktop boot connection login loading menu"
    end}]])
    host.key("F5")
    assert(host.dialog() and host.same("userid_code"))
    click_control("msgbox_close")

    click_control("options")
    assert(host.screen() == "login.options")
    local focus = host.focus()
    host.key("Tab")
    assert(host.focus() ~= focus, "Reloaded foreground order must deliver Tab to the retained Login")
    return nil
end

local function caret()
    host.advance(60000)
    host.window_focus(true)
    host.key("Tab")
    host.advance(0)
    assert(host.focus() == "userid_name" and host.text_active())
    assert(host.caret_visible(), "Caret starts hidden")
    assert(not host.redraw(), "Unexpected Login animation at idle")
    local wait = host.wait_timeout()
    assert(wait == 1000, "First caret wake was " .. wait)
    host.advance(999)
    assert(host.caret_visible() and host.wait_timeout() == 1 and not host.take_redraw())
    host.advance(1)
    assert(not host.caret_visible() and host.take_redraw() and not host.take_redraw())
    host.advance(1000)
    assert(host.caret_visible() and host.take_redraw())

    host.compose("draft")
    host.advance(0)
    assert(host.text_active() and host.wait_timeout() == -1)
    host.compose("")
    host.advance(0)
    assert(host.caret_visible() and host.wait_timeout() == 1000)
    host.window_focus(false)
    host.advance(0)
    assert(not host.text_active() and host.wait_timeout() == -1)
    host.window_focus(true)
    host.advance(0)
    assert(host.text_active() and host.wait_timeout() == 1000)

    host.remember("userid_name")
    host.edit_caret([[return { interval = function(visible) return visible and 250 or 400 end }]])
    host.key("F5")
    assert(not host.dialog() and not host.same("userid_name") and host.focus() == "userid_name")
    host.advance(65000)
    assert(host.caret_visible() and host.wait_timeout() == 250)
    host.take_redraw()
    host.advance(250)
    assert(not host.caret_visible() and host.wait_timeout() == 400 and host.take_redraw())

    host.remember("userid_name")
    host.edit_caret([[return { interval = function() return 0 end }]])
    host.key("F5")
    assert(host.dialog() and host.same("userid_name"))
    click_control("msgbox_close")

    host.edit_caret([[return { interval = function() return 1000 end }]])
    local function reload_update(plan)
        host.remember("userid_name")
        host.edit_update("return { update = function() return " .. string.format("%q", plan) .. " end }")
        host.key("F5")
    end
    local phases = "startup opening-clock session-clock screen music autosave preferences"
    reload_update("caret " .. phases)
    assert(not host.dialog() and not host.same("userid_name") and host.focus() == "userid_name")
    host.advance(1000)
    assert(not host.caret_visible() and host.take_redraw())

    reload_update("caret " .. phases .. " caret")
    assert(host.dialog() and host.same("userid_name"))
    click_control("msgbox_close")

    reload_update(phases)
    assert(not host.dialog() and not host.same("userid_name") and host.focus() == "userid_name")
    host.advance(1000)
    assert(not host.caret_visible() and host.take_redraw())
    host.edit_caret_phase([[return { sample = function(elapsed)
        local phase = elapsed % 300
        return phase < 175 and phase - 175 or 300 - phase
    end }]])
    reload_update("caret " .. phases)
    assert(not host.dialog() and not host.same("userid_name") and host.focus() == "userid_name")
    host.advance(30000)
    local wait = host.wait_timeout()
    assert(not host.caret_visible() and wait == 175, "Replacement caret wait was " .. wait)
    host.take_redraw()
    host.advance(174)
    assert(not host.caret_visible() and host.wait_timeout() == 1 and not host.take_redraw())
    host.advance(1)
    assert(host.caret_visible() and host.wait_timeout() == 125 and host.take_redraw())
    host.advance(475)
    assert(not host.caret_visible() and host.wait_timeout() == 125 and host.take_redraw())

    host.edit_caret_phase([[return { sample = function() return 0 end }]])
    reload_update(phases)
    assert(host.dialog() and host.same("userid_name"))
    click_control("msgbox_close")

    host.edit_caret_phase([[return { sample = function(elapsed)
        if elapsed > 0 then return 60001 end
        return 100
    end }]])
    reload_update(phases)
    assert(not host.dialog() and not host.same("userid_name") and host.caret_visible())
    host.advance(100)
    assert(not host.has_caret_phase() and host.take_redraw() and host.wait_timeout() == 16)

    host.quit()
    assert(host.closed())
    host.take_redraw()
    host.advance(1000)
    assert(not host.take_redraw())
    return nil
end

local function caret_wake()
    host.advance(60000)
    host.window_focus(true)
    host.key("Tab")
    host.advance(0)
    assert(host.focus() == "userid_name" and host.wait_timeout() == 1000)

    local function reload_wake(source)
        host.remember("userid_name")
        host.edit_wake(source)
        host.key("F5")
        assert(not host.dialog() and not host.same("userid_name") and host.focus() == "userid_name")
        host.advance(60000)
    end

    reload_wake([[return {wake = function(now, animation, opening, music, saving, autosave,
                                         held, audio, screen, operation, remote_delay, caret_delay)
        if animation then return 16 end
        if caret_delay > 0 then return math.max(1, caret_delay // 2) end
        return nil
    end}]])
    assert(host.caret_visible() and host.wait_timeout() == 500)
    host.advance(500)
    assert(host.caret_visible() and host.wait_timeout() == 250)

    reload_wake([[return {wake = function(now, animation)
        return animation and 16 or 3000
    end}]])
    assert(host.caret_visible() and host.wait_timeout() == 1000)
    host.advance(999)
    assert(host.caret_visible() and host.wait_timeout() == 1)
    host.advance(1)
    assert(not host.caret_visible() and host.wait_timeout() == 1000)

    reload_wake([[return {wake = function(_, animation)
        return animation and 16 or nil
    end}]])
    assert(host.caret_visible() and host.wait_timeout() == 1000)
    host.compose("draft")
    host.advance(0)
    assert(host.wait_timeout() == -1)
    return nil
end

return {run = run, reload = reload, standalone = standalone, key_policy = key_policy,
        foreground_reload = foreground_reload, caret = caret, caret_wake = caret_wake}
