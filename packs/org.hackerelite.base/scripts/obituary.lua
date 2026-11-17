-- SPDX-License-Identifier: GPL-3.0-or-later
local function wrap(value)
    return ((value + 0x80000000) & 0xffffffff) - 0x80000000
end
local function divide(value, divisor)
    if value < 0 then return -((-value) // divisor) end
    return value // divisor
end
local function evaluate()
    local money = math.min(host.fact("balance"), 10000000)
    local uplink, neuro = host.fact("uplink"), host.fact("neuromancer")
    local special = host.fact("special_missions")
    local lives, systems, hacks = host.fact("lives_ruined"), host.fact("systems_destroyed"), host.fact("high_security_hacks")
    local completed = 0
    for index = 0, 15 do completed = completed + ((special >> index) & 1) end
    local score = wrap((host.fact("uplink_score") + lives + systems + hacks +
        divide(money, 100) + divide(host.fact("gateway_value"), 1000) + completed * 200) * 100)
    if host.warez() then score = 0 end
    host.capture(money, uplink, neuro, special, lives, systems, hacks, score)
    return nil
end
return {evaluate=evaluate}
