-- SPDX-License-Identifier: GPL-3.0-or-later
local function default_palette(border)
    local x = host.bounds(border, "x") + 5
    local y = host.bounds(border, "y")
    host.interact("reset", border)
    local normal = host.rgb(x, y)
    for _, state in ipairs({"hover", "press"}) do
        host.interact(state, border)
        local outline = host.rgb(x, y)
        local red, green, blue = outline >> 16, (outline >> 8) & 255, outline & 255
        assert(outline ~= normal and red >= 76 and red <= 77 and red == green and blue >= 178 and blue <= 179,
            "Default outline was missing in " .. state)
    end
    host.interact("reset", border)
end

local function replacement_palette(border, progress)
    local x, y = host.bounds(border, "x") + 5, host.bounds(border, "y")
    local fill_x, fill_y = host.bounds(progress, "x") + 2, host.bounds(progress, "y") + 2
    host.interact("reset", border)
    local normal = host.rgb(x, y)
    assert(normal >> 16 > (normal & 255) + 40, "Explicit border lost precedence over the palette")
    assert(host.bounds(progress, "w") > 2)
    local fill = host.rgb(fill_x, fill_y)
    assert(fill == 0x0000ff, string.format("Replacement default fill was %06x", fill))
    for _, state in ipairs({"hover", "press"}) do
        host.interact(state, border)
        assert(host.rgb(x, y) == 0xff00ff, "Replacement default outline did not render in " .. state)
    end
    host.interact("reset", progress)
    host.interact("hover", progress)
    assert(host.rgb(fill_x, fill_y) == 0x00ff00, "Replacement default hover fill did not render")
    host.interact("reset", progress)
end

local function replacement(destination_caption, caption_wait, legacy)
    local source_caption = legacy and "Legacy source" or "Select source"
    local title = "filecopier_title 1"
    local border = "filecopier_border 1"
    local progress = "filecopier_progress 1"
    local close = "filecopier_close 1"

    assert(host.bounds(title, "x") == 245 and host.bounds(title, "y") == 420)
    assert(host.bounds(progress, "w") == 90 and host.caption(progress) == source_caption)
    assert(not host.selected())
    assert(host.tooltip(title) == "File Copier")
    assert(host.tooltip(border) == "")
    assert(host.tooltip(progress) == "Shows the fraction of the download already completed")
    assert(host.tooltip(close) == "Close the FileCopier (and stop downloading)")
    default_palette(border)
    host.mouse(border, false)
    assert(not host.selected())
    host.mouse(title, false)
    host.bind_source()

    host.tick(100)
    host.tick(1)
    assert(host.caption(progress) == "Downloading..." and host.bounds(progress, "w") == 90)
    host.tick(1000)
    assert(host.bounds(title, "x") == 15 and host.bounds(title, "y") == 140)
    assert(host.bounds(progress, "x") == 45 and host.bounds(progress, "y") == 142)
    assert(host.bounds(close, "x") == 150 and host.bounds(close, "y") == 141)

    local work_width = host.bounds(progress, "w")
    assert(work_width > 0 and work_width < 90)
    host.complete_download()
    local ready_width = host.bounds(progress, "w")
    if legacy then
        assert(ready_width >= work_width and ready_width < 90)
        host.tick(30)
        local partial = host.caption(progress)
        assert(#partial > 0 and #partial < #destination_caption and destination_caption:sub(1, #partial) == partial,
            "The selected fallback delay did not preserve the partial reveal")

        local control = host.control(close)
        host.select_manifest("copier-legacy-work", "new-caption")
        host.release_other(false)
        host.move(close)
        assert(host.current() == close, "Pointer did not reach the released Copier close control")
        host.key("F5", false)
        local diagnostic = host.diagnostic()
        assert(diagnostic == "", diagnostic)
        assert(host.control(close) ~= control, "Fallback caption policy did not reload")
        assert(host.caption(progress) == partial and host.bounds(progress, "w") == ready_width)
        source_caption = "Choose another source"
    else
        assert(ready_width == 90)
    end
    host.tick(caption_wait)
    assert(host.caption(progress) == destination_caption)
    if legacy then
        host.activate(progress)
        host.tick(0)
        assert(host.selected())
    end
    host.store()
    host.tick(1000)
    host.tick(1000)
    assert(host.caption(progress) == source_caption)
    local idle_width = legacy and -2147483648 or 90
    assert(host.bounds(progress, "w") == idle_width, "The idle bar did not use the selected progress policy")

    host.mouse(close, false)
    assert(not host.exists(title) and not host.exists(progress) and not host.exists(close))
    assert(host.diagnostic() == "")
    if legacy then host.select_manifest("copier-legacy-work", "original") end
    return nil
end

local function reject_policy(pack, manifest, message, progress, target)
    local prior, work = host.control(progress), host.progress()
    local caption = host.caption(progress)
    host.select_manifest(pack, manifest)
    host.move(target or progress)
    host.key("F5", false)
    local error_message = host.diagnostic()
    assert(host.modal() and host.contains(error_message, message), error_message)
    assert(host.control(progress) == prior and host.progress() == work and host.caption(progress) == caption)
    host.dismiss()
end

local function reload()
    local title, progress, close = "filecopier_title 1", "filecopier_progress 1", "filecopier_close 1"
    local pack, border = "copier-live-layout", "filecopier_border 1"
    local hud = host.control("hud_memory")
    assert(host.caption(progress) == "Select source" and host.bounds(progress, "w") == 120)
    default_palette(border)
    host.mouse(progress, false)
    host.bind_source()
    host.tick(100)
    host.tick(250)
    assert(host.caption(progress) == "Downloading..." and host.progress() > 0)
    local prior = host.control(progress)
    local work = host.progress()

    host.select_manifest(pack, "invalid")
    host.move(progress)
    host.key("F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "missing-copier-close.tif"), diagnostic)
    assert(host.control(progress) == prior and host.progress() == work)
    host.dismiss()

    host.select_manifest(pack, "bad-palette")
    host.move(progress)
    host.key("F5", false)
    diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Incomplete default file tool palette"), diagnostic)
    assert(host.control(progress) == prior and host.progress() == work)
    host.dismiss()

    host.select_manifest(pack, "bad-tooltips")
    host.move(progress)
    host.key("F5", false)
    diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "copier-live-layout:missing-tip"), diagnostic)
    assert(host.control(progress) == prior and host.progress() == work)
    assert(host.tooltip(title) == "File Copier")
    host.dismiss()

    host.select_manifest(pack, "bad-travel")
    host.move(progress)
    host.key("F5", false)
    diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Incomplete file tool travel"), diagnostic)
    assert(host.control(progress) == prior and host.progress() == work)
    host.dismiss()

    host.select_manifest(pack, "bad-resting-fill")
    host.move(progress)
    host.key("F5", false)
    diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Invalid file tool resting progress fill"), diagnostic)
    assert(host.control(progress) == prior and host.progress() == work)
    host.dismiss()

    reject_policy(pack, "missing-source", "Missing file window caption 'status.source'", progress)
    reject_policy(pack, "bad-requirements", "Missing file window caption 'status.extra'", progress)
    reject_policy(pack, "bad-eligibility", "declared export 'eligible' is missing", progress)

    host.select_manifest(pack, "alternate-requirements")
    local px, py = host.bounds(border, "x") + 5, host.bounds(border, "y") + 5
    host.down_at(px, py)
    assert(host.pressed(border) or host.pressed(progress))
    local x, y = host.bounds(title, "x"), host.bounds(title, "y")
    work = host.progress()
    host.key("F5", false)
    assert(host.diagnostic() == "" and host.control(progress) ~= prior)
    assert(host.control("hud_memory") == hud and host.progress() == work)
    assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y)
    assert(host.bounds(progress, "x") == x + 50 and host.bounds(progress, "y") == y + 2)
    assert(host.tooltip(title) == "Copy panel", "The fallback displaced the explicit title tooltip")
    assert(host.tooltip(progress) == "Transfer progress v1.0")
    assert(host.tooltip(close) == "")
    assert(host.caption(progress) == "Downloading..." and host.bounds(progress, "w") == host.progress_width(90))
    local close_x, close_y = host.bounds(close, "x"), host.bounds(close, "y")
    assert(px >= close_x and px < close_x + 16 and py >= close_y and py < close_y + 13)
    host.release_at(px, py)
    host.activate_retired(prior)
    host.tick(0)
    assert(not host.selected() and host.exists(close))

    host.tick(650)
    assert(host.bounds(title, "x") == 15 and host.bounds(title, "y") == 140)
    assert(host.progress() > work)
    local downloading_width = host.bounds(progress, "w")
    assert(downloading_width > 0 and downloading_width < 90)
    replacement_palette(border, progress)

    host.interact("reset", border)
    local overlap_x, overlap_y = host.bounds(progress, "x") + 2, host.bounds(progress, "y") + 2
    assert(overlap_x >= host.bounds(border, "x") and overlap_x < host.bounds(border, "x") + host.bounds(border, "w"))
    assert(overlap_y >= host.bounds(border, "y") and overlap_y < host.bounds(border, "y") + host.bounds(border, "h"))
    local bundled_pixel = host.rgb(overlap_x, overlap_y)
    assert(bundled_pixel == 0x0000ff, string.format("Expected blue progress, saw %06x", bundled_pixel))

    host.select_manifest(pack, "border-over-progress")
    prior = host.control(progress)
    host.move(title)
    host.key("F5", false)
    local order_error = host.diagnostic()
    assert(order_error == "", order_error)
    assert(host.control(progress) ~= prior, "F5 did not reload the File Copier")
    host.interact("reset", border)
    local overlap = host.rgb(overlap_x, overlap_y)
    assert(overlap >> 16 > (overlap & 255), "The replacement should put the red border over blue progress")

    reject_policy(pack, "bad-layers", "Unknown or repeated file tool draw order entry: border", progress, title)
    host.interact("reset", border)
    assert(host.rgb(overlap_x, overlap_y) == overlap, "An invalid order changed the accepted drawing")

    host.select_manifest(pack, "alternate-requirements")
    host.move(title)
    host.key("F5", false)
    order_error = host.diagnostic()
    assert(order_error == "" and host.control(progress) ~= prior, order_error)

    local hit_x = math.max(host.bounds(border, "x"), host.bounds(close, "x")) + 2
    local hit_y = math.max(host.bounds(border, "y"), host.bounds(close, "y")) + 2
    host.select_manifest(pack, "border-over-close")
    host.down_at(hit_x, hit_y)
    assert(host.pressed(close), "Bundled pointer order should put close above border")
    prior, work = host.control(progress), host.progress()
    host.key("F5", false)
    order_error = host.diagnostic()
    assert(order_error == "" and host.control(progress) ~= prior, order_error)
    assert(host.control("hud_memory") == hud and host.progress() == work)
    host.release_at(hit_x, hit_y)
    assert(host.exists(close), "Reload allowed an in-flight release to close the tool")

    prior = host.control(progress)
    reject_policy(pack, "bad-pointer-order", "Incomplete file tool pointer order", progress, title)
    host.select_manifest(pack, "alternate-requirements")
    host.down_at(hit_x, hit_y)
    assert(host.pressed(border) and not host.pressed(close), "The accepted replacement should put border above close")
    host.key("F5", false)
    order_error = host.diagnostic()
    assert(order_error == "" and host.control(progress) ~= prior, order_error)
    host.release_at(hit_x, hit_y)
    assert(host.exists(close), "Restoring the default order retargeted a held press")
    return nil
end

local function authored_controls()
    local title, progress, close = "filecopier_title 1", "filecopier_progress 1", "filecopier_close 1"
    local pack, border = "copier-live-layout", "filecopier_border 1"
    local downloading_width = host.bounds(progress, "w")
    local work = host.progress()
    local hit_x = math.max(host.bounds(border, "x"), host.bounds(close, "x")) + 2
    local hit_y = math.max(host.bounds(border, "y"), host.bounds(close, "y")) + 2

    reject_policy(pack, "duplicate-control-id", "Invalid or duplicate file tool control ID", progress, title)
    reject_policy(pack, "partial-control-ids", "Incomplete file tool control IDs", progress, title)

    local authored_close = "fixture-copier-close 1"
    host.select_manifest(pack, "authored-controls")
    host.down_at(hit_x, hit_y)
    assert(host.pressed(close))
    host.key("F5", false)
    assert(host.diagnostic() == "" and not host.exists(close) and host.exists(authored_close), host.diagnostic())
    host.release_at(hit_x, hit_y)
    assert(host.exists(authored_close) and host.progress() >= work)
    host.down_at(hit_x, hit_y)
    assert(host.pressed(border) and not host.pressed(authored_close), "Declaration order did not place border above close")

    host.select_manifest(pack, "alternate-requirements")
    host.key("F5", false)
    host.release_at(hit_x, hit_y)
    assert(host.diagnostic() == "" and host.exists(close) and not host.exists(authored_close), host.diagnostic())

    host.complete_download()
    host.tick(1000)
    assert(host.caption(progress) == "Copy ready", "Replacement completion caption was skipped")
    local ready_width = host.bounds(progress, "w")
    assert(ready_width >= downloading_width and ready_width < 90, "Completion filled the replacement bar")
    host.store()
    assert(host.bounds(progress, "w") == ready_width)
    host.tick(1000)
    host.tick(1000)
    assert(host.caption(progress) == "Select source" and host.bounds(progress, "w") == 22,
        "Reset did not use the quarter fill of the accepted layout")

    host.mouse(close, false)
    assert(not host.exists(title) and host.diagnostic() == "")
    return nil
end

local function zero_width_reload()
    local instance = host.instance()
    local close = "filecopier_close " .. instance
    local progress = "filecopier_progress " .. instance
    local control = host.control(progress)
    assert(host.required() == 0 and host.completed() == 1)
    assert(host.bounds(progress, "w") == -2147483648, "The x87 bar lost its signed indefinite width")

    host.move_at(260, 350)
    host.release_other(false)
    host.tick(1)

    host.select_manifest("copier-integer-width", "invalid")
    host.move(close)
    assert(host.current() == close, "The pointer did not reach the Copier close control")
    host.key("F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Invalid file tool work width conversion"), diagnostic)
    assert(host.control(progress) == control and host.bounds(progress, "w") == -2147483648)
    host.dismiss()

    host.select_manifest("copier-integer-width", "integer")
    host.move(close)
    host.key("F5", false)
    assert(not host.modal() and host.diagnostic() == "" and host.control(progress) ~= control)
    assert(host.required() == 0 and host.completed() == 1, "Reload changed accepted work counters")
    assert(host.bounds(progress, "w") == 120, "The integer conversion did not fill the zero-work bar")
    return nil
end

local function invalid_opening_caption(expected)
    host.mouse("hud_software", false)
    host.tick(600)
    host.point_at("hud_swmenu 1")
    host.tick(600)
    local row = host.find_control("hud_software ", "File_Copier")
    assert(row ~= "", "The installed copier was absent from Software")
    host.sounds("sounds/runsoftware.wav", -1)
    host.mouse(row, false)
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, expected), diagnostic)
    assert(host.modal() and not host.exists("filecopier_progress 1") and not host.exists("svb_priority 0"))
    assert(host.sounds("sounds/runsoftware.wav", -1) == 0)
    return nil
end

return {
    replacement = function() return replacement("Select memory slot", 1000) end,
    legacy_work = function() return replacement("Ready to store", 400, true) end,
    reload = reload,
    authored_controls = authored_controls,
    invalid_initial = function() return invalid_opening_caption("Unknown file tool initial caption recipe") end,
    invalid_fallback = function() return invalid_opening_caption("cannot read undeclared catalog namespace 'unlisted'") end,
    zero_width_reload = zero_width_reload,
}
