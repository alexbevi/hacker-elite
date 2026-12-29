-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_cue(resource, gain)
    host.edit(string.format("return {configure = function() host.cue(%q, %d); return nil end}", resource, gain))
    host.key("F5")
end

local function reload()
    host.expect_gain(125)
    select_cue("replacement.wav", 80)
    assert(not host.dialog())
    host.expect_gain(200)

    select_cue("replacement.wav", 60)
    assert(not host.dialog())
    host.expect_gain(150)

    host.key("Tab")
    assert(host.text_active())
    select_cue("missing.wav", 50)
    assert(host.dialog() and host.text_active())
    host.close_dialog()
    host.expect_gain(150)

    host.edit("return {configure = function() return nil end}")
    host.key("F5")
    assert(not host.dialog())
    host.expect_silent()
    return nil
end

return {reload = reload}
