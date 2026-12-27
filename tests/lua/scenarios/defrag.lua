-- SPDX-License-Identifier: GPL-3.0-or-later
local title = "defrag_title 1"
local border = "defrag_border 1"
local progress = "defrag_progress 1"
local close = "defrag_close 1"

local function start()
    assert(host.bounds(title, "x") == 225 and host.bounds(close, "x") == 425)
    assert(host.caption(title) == "Begin pass" and host.caption(close) == "Stop pass")
    assert(host.bounds(progress, "w") == 0 and host.caption(progress) == "Ready")
    host.mouse(title, false)
    host.tick(100)
    assert(host.bounds(progress, "w") == 0 and host.caption(progress) == "Ready")
    host.mouse(border, false)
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

local function reload()
    local width = host.bounds(progress, "w")
    local prior = host.control(close)
    assert(width > 0 and width < 90 and host.caption(progress) == "Compacting")
    host.move(close)
    host.key("F5", false)
    assert(host.diagnostic() == "" and host.control(close) ~= prior)
    assert(host.caption(close) == "Stop pass" and host.bounds(progress, "w") == width)
    assert(host.caption(progress) == "Compacting")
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

return {start = start, keep_running = keep_running, reload = reload, memory = memory}
