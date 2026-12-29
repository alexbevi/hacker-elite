-- SPDX-License-Identifier: GPL-3.0-or-later

local function request_pickup(eligible)
    if eligible then host.pickup() end
end

local function tick(phase, bound, available, remote, connected, eligible)
    if phase == "target" then
        if bound then return "start" end
        request_pickup(eligible)
        return "hold"
    end
    if phase == "finished" then
        request_pickup(eligible)
        return "reset"
    end
    if phase ~= "decrypting" then error("Invalid Decrypter phase") end
    if remote and not connected then return "retire" end
    if not available then
        request_pickup(eligible)
        return "missing"
    end
    if host.advance() then
        request_pickup(eligible)
        return "finish"
    end
    return "work"
end

return { tick = tick }
