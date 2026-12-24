-- SPDX-License-Identifier: GPL-3.0-or-later
local connection = {}
local dialler = (...).dialler

function connection.status(id)
    local function bounds(measured)
        if measured then return 10, 738, 1004, 20 end
        return 654, 738, 370, 20
    end

    local function place()
        host.label(id, "", bounds(false))
    end

    local function reveal(key, duration)
        local x, y, w, h = bounds(host.measured(key))
        host.caption(id, key, x, y, w, h, duration)
    end

    return { place = place, reveal = reveal }
end

function connection.after(delay, phase)
    host.wait(delay)
    return phase
end

function connection.cache(...)
    for _, name in ipairs({...}) do host.cache(name .. ".wav") end
    dialler.cache()
end

function connection.localhost(mac)
    local image = mac and "start/localhost_mac.tif" or "start/localhost_linux.tif"
    host.image("start_localhost", image, 230, 200, 64, 78)
    host.image("start_key", "analyser/nonsecure.tif", 330, 220, 32, 32)
    host.link("start_keylink", 287, 235, 42, 4)
end

function connection.server(x)
    host.image("start_target", "start/publicaccessserver.tif", x, 320, 100, 100)
end

function connection.lock(x)
    host.image("start_lock", "analyser/secure.tif", x, 340, 32, 32)
    host.link("start_locklink", x + 32, 355, 31, 4)
end

function connection.move_lock(x, link_x)
    local y = host.bound("start_lock", "y")
    local width = host.bound("start_lock", "w")
    local height = host.bound("start_lock", "h")
    host.move("start_lock", x, 340, 500)
    host.move("start_locklink", (link_x or x) + width, y - 1 + height // 2, 500)
end

function connection.join()
    local x = host.bound("start_key", "x")
    local y = host.bound("start_key", "y")
    host.diagonal("start_link", x + 8 + host.bound("start_key", "w") // 2,
                  y + 8 + host.bound("start_key", "h") // 2, host.bound("start_lock", "x") - x - 16)
end

function connection.prepare_dialler()
    dialler.prepare(400, 170)
end

function connection.sequence(steps, address)
    local function dial(index)
        local cursor = dialler.advance(address, index)
        if cursor then return cursor end
        connection.join()
        local next_step = steps.acknowledge()
        host.group_hide()
        return next_step
    end

    local function advance(phase, now, mac)
        if phase == "keypad" then
            if steps.keypad then steps.keypad() end
            host.group_show()
            if now <= dialler.interval then return connection.after(dialler.interval - now, "1") end
            return dial(1)
        end
        local index = tonumber(phase)
        if index then return dial(index) end
        return steps[phase](mac)
    end

    return {
        open = function() return "start" end,
        compose = function(phase, now, mac) return steps[phase](mac) end,
        handle = advance,
    }
end

return connection
