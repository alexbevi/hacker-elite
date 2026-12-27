-- SPDX-License-Identifier: GPL-3.0-or-later
local title = "filedeleter_title 1"
local border = "filedeleter_border 1"
local progress = "filedeleter_progress 1"
local close = "filedeleter_close 1"

local function begin()
    assert(host.bounds(title, "x") == 205 and host.bounds(title, "y") == 430)
    assert(host.bounds(progress, "w") == 82 and host.caption(progress) == "Select target")
    host.mouse(border, false)
    assert(not host.selected())
    if host.exists("okbutton 0 0 127.0.0.1") then
        host.mouse("okbutton 0 0 127.0.0.1", false)
    end
    host.tick(1000)
    host.move("hud_memory")
    host.mouse("hud_memory", false)
    assert(host.exists("memory_block 0"), "Memory did not open: " .. host.diagnostic())
    host.mouse(title, false)
    assert(host.selected())
    host.mouse("memory_block 0", false)

    for _ = 1, 20 do
        if host.deleting() then break end
        host.tick(50)
    end
    assert(host.deleting())
    host.tick(1)
    assert(host.caption(progress) == "Deleting...")
    assert(host.bounds(progress, "x") == host.bounds(title, "x") + 33)
    assert(host.bounds(progress, "y") == host.bounds(title, "y") + 4)
    assert(host.bounds(close, "x") == host.bounds(title, "x") + 132)
    assert(host.bounds(close, "y") == host.bounds(title, "y") + 5)
end

local function cancel()
    begin()
    host.mouse(close, false)
    assert(not host.exists(progress))
    return nil
end

local function finish()
    begin()
    host.move(close)
    local old_close = host.control(close)
    local width_before = host.bounds(progress, "w")
    host.key("F5", false)
    assert(host.diagnostic() == "" and host.control(close) ~= old_close and host.deleting())
    assert(host.bounds(progress, "w") == width_before and host.caption(progress) == "Deleting...")
    local last_partial
    for _ = 1, 100 do
        if host.finished() then break end
        host.tick(50)
        local width = host.bounds(progress, "w")
        if not host.finished() and width > 0 and width < 82 then last_partial = width end
    end
    assert(host.finished() and last_partial and host.bounds(progress, "w") == last_partial)
    host.tick(1)
    assert(host.caption(progress) == "File removed")
    for _ = 1, 20 do
        if not host.finished() then break end
        host.tick(50)
    end
    assert(not host.finished() and host.bounds(progress, "w") == 82)
    host.tick(1)
    assert(host.caption(progress) == "Pick a file")
    host.release_other(false)
    host.mouse(close, false)
    assert(not host.exists(progress))
    return nil
end

return {cancel = cancel, finish = finish}
