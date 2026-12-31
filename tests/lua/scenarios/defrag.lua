-- SPDX-License-Identifier: GPL-3.0-or-later
local title = "defrag_title 1"
local border = "defrag_border 1"
local progress = "defrag_progress 1"
local close = "defrag_close 1"

local function click(control)
    host.move(control)
    host.mouse(control, false)
end

local function launch()
    host.tick(0)
    click("hud_memory")
    click("hud_software")
    host.tick(600)
    click("hud_swmenu 1")
    host.tick(500)
    click("hud_software 0")
    assert(host.exists(title), "Software launcher did not open Defrag")
    return nil
end

local function assert_ready()
    local diagnostic = host.diagnostic()
    assert(diagnostic == "" and not host.modal(), diagnostic)
    assert(host.bounds(progress, "w") == 0 and host.caption(progress) == "Ready", "Defrag left its ready state")
end

local function paused_start()
    host.set_speed(0)
    host.tick(0)
    click(title)
    host.tick(400)
    assert_ready()
    host.set_speed(1)
    return nil
end

local function reload_start_pack(manifest)
    host.select_manifest("defrag-start-policy", manifest)
    host.move(border)
    host.key("F5", false)
    assert_ready()
end

local function deny_start_and_reload()
    click(border)
    host.tick(400)
    assert_ready()

    for _, manifest in ipairs({"bad-action", "command-with-argument", "command-without-permission", "duplicate-command"}) do
        reload_start_pack(manifest)
        click(border)
        host.tick(1)
        local expected = manifest == "duplicate-command" and "Only one command is allowed per action"
            or "File tool command was not authorized for the pending release"
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, expected), diagnostic)
        assert(host.exists(close) and host.caption(progress) == "Ready")
        host.dismiss()
    end
    reload_start_pack("legacy-action")
    return nil
end

local function start_default()
    assert(host.bounds(progress, "w") == 0 and host.caption(progress) == "Ready")
    click(title)
    return nil
end

local function partial(minimum)
    for _ = 1, 20 do
        if host.bounds(progress, "w") >= minimum then break end
        host.tick(100)
    end
    local width = host.bounds(progress, "w")
    assert(width >= minimum and width <= minimum + 5, "Defrag missed the partial scan")
    return nil
end

local function assert_closed()
    assert(not host.exists(close) and not host.exists(progress), "Closed Defrag controls survived")
end

local function close_window()
    click(close)
    assert_closed()
    return nil
end

local function close_priority()
    host.show_modal()
    host.activate(title)
    host.activate(close)
    host.tick(0)
    assert(host.modal())
    host.dismiss()
    host.tick(0)
    assert_ready()

    host.activate(close)
    host.activate(title)
    host.tick(0)
    assert_closed()
    return nil
end

local function check_colors(control, normal, hover, pressed)
    local x, y = host.bounds(control, "x") + 1, host.bounds(control, "y") + 1
    for state, color in pairs({reset = normal, hover = hover, press = pressed}) do
        host.interact("reset", control)
        host.interact(state, control)
        assert(host.rgb(x, y) == color, "Wrong button fill in " .. state)
    end
    host.interact("reset", control)
end

local function first_ink_row(control, offset)
    local x, y = host.bounds(control, "x"), host.bounds(control, "y")
    for row = 0, host.bounds(control, "h") - 1 do
        if host.ink(x + offset, y + row, 16, 1, 190) > 0 then return row end
    end
    error("Button label did not render")
end

local function start(queue_close)
    assert(host.bounds(title, "x") == 225 and host.bounds(close, "x") == 425)
    assert(host.caption(title) == "Begin pass" and host.caption(close) == "Stop pass")
    assert(host.bounds(progress, "w") == 0 and host.caption(progress) == "Ready")
    check_colors(title, 0x26354c, 0x263573, 0x263573)
    check_colors(close, 0x26354c, 0x263573, 0x263573)
    host.mouse(title, false)
    host.tick(100)
    assert(host.bounds(progress, "w") == 0 and host.caption(progress) == "Ready")
    if queue_close then
        host.activate(close)
        host.activate(border)
        host.tick(0)
        host.tick(1)
        local diagnostic = host.diagnostic()
        assert(diagnostic == "", diagnostic)
        assert(host.caption(progress) == "Compacting", "Queued Start did not begin compaction")
    else
        host.mouse(border, false)
    end
    if not host.exists("memory_block 0") then
        host.move("hud_memory")
        host.mouse("hud_memory", false)
    end
    assert(host.exists("memory_block 0"), "Memory did not open before the scan")
    return nil
end

local function keep_running()
    local original = host.control(close)
    local width = host.bounds(progress, "w")
    host.mouse(close, false)
    assert(host.diagnostic() == "" and host.control(close) == original and host.original_bank())
    for _ = 1, 5 do
        host.tick(100)
        if host.bounds(progress, "w") > width then break end
    end
    assert(host.bounds(progress, "w") > width and host.original_bank())
    return nil
end

local function progress_ink_origin()
    local x, y = host.bounds(progress, "x"), host.bounds(progress, "y")
    local height = host.bounds(progress, "h")
    for column = 0, 25 do
        if host.ink(x + column, y, 1, height, 190) > 0 then
            return column, first_ink_row(progress, column)
        end
    end
    error("Progress caption did not render")
end

local function reload()
    local width = host.bounds(progress, "w")
    local prior = host.control(close)
    assert(width > 0 and width < 90 and host.caption(progress) == "Compacting")
    local first_row = first_ink_row(close, 0)
    local caption_x, caption_y = progress_ink_origin()
    assert(caption_x >= 5 and caption_x < 13, "The default caption missed its inset")

    local function reject(manifest, message)
        host.select_manifest("defrag-window", manifest)
        host.move(close)
        host.key("F5", false)
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, message), diagnostic)
        assert(host.control(close) == prior and host.bounds(progress, "w") == width)
        assert(host.caption(progress) == "Compacting")
        host.dismiss()
    end

    reject("bad-style", "Invalid file tool label placement or fill")
    reject("bad-caption-placement", "Invalid file tool caption placement")
    local retained_x, retained_y = progress_ink_origin()
    assert(retained_x == caption_x and retained_y == caption_y, "Invalid placement moved the current caption")

    host.select_manifest("defrag-window", "styled")
    host.move(close)
    host.key("F5", false)
    assert(host.diagnostic() == "" and host.control(close) ~= prior)
    host.activate_retired(prior)
    host.tick(0)
    assert(host.caption(close) == "Stop pass" and host.bounds(progress, "w") == width)
    assert(host.caption(progress) == "Compacting")
    local moved_x, moved_y = progress_ink_origin()
    assert(moved_x == caption_x + 8 and moved_y == caption_y + 2, "The replacement did not move the caption")
    check_colors(close, 0x804020, 0x208040, 0x402080)
    assert(host.rgb(host.bounds(title, "x") + 1, host.bounds(title, "y") + 1) == 0x204080)
    assert(first_ink_row(close, 22) == first_row + 3, "The replacement baseline did not move")
    assert(host.ink(host.bounds(close, "x"), host.bounds(close, "y"), 16, host.bounds(close, "h"), 190) == 0,
        "The replacement label did not move right")
    host.select_manifest("defrag-window", "original")
    return nil
end

local function memory()
    local width = host.bounds(progress, "w")
    assert(host.caption(progress) == "Packed" and width > 0 and width < 90)
    assert(host.exists("memory_block 0"))
    local color = host.rgb(860, 245)
    local green, blue = (color >> 8) & 255, color & 255
    assert(green > blue + 15, "Memory omitted the compacted file from its first slot")
    return nil
end

local function finish(expected_caption)
    for _ = 1, 120 do
        if host.caption(progress) == expected_caption then return end
        host.tick(100)
    end
    assert(host.caption(progress) == expected_caption, "Defrag did not finish")
end

return {
    launch = launch,
    start = start,
    start_after_queued_close = function() return start(true) end,
    close_priority = close_priority,
    start_default = start_default,
    paused_start = paused_start,
    deny_start_and_reload = deny_start_and_reload,
    partial_default = function() return partial(8) end,
    partial_replacement = function() return partial(6) end,
    keep_running = keep_running,
    reload = reload,
    close_window = close_window,
    finish_default = function()
        finish("Complete")
        host.activate(title)
        host.activate(close)
        host.tick(0)
        assert_closed()
        return nil
    end,
    finish_early = function()
        finish("Complete")
        assert(host.bounds(progress, "w") == 120, "Early completion did not fill the progress bar")
        return close_window()
    end,
    finish_replacement = function()
        finish("Packed")
        memory()
        return close_window()
    end,
}
