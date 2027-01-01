-- SPDX-License-Identifier: GPL-3.0-or-later
-- Evaluation and store order: docs/evidence/password-breaker.md.
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local compare, truncate = host.ext_compare, host.ext_truncate
local modifiers = {[0]=0.0, 2.0, 1.5, 0x1.333334p0, 1.0, 1.0, 0x1.ccccccp-1, 0x1.666666p-1, 0.5, 0.5, 0.5}
local alphabet = "abcdefghijklmnopqrstuvwxyz"

local function variance(base)
    local sum, last = 0.0
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), number(0x1p-31)), number(sum))
        sum = host.ext_store_float(last)
    end
    local normal = add(mul(div(integer(15), integer(3)), sub(last, integer(6))), integer(0))
    if compare(normal, integer(-15)) < 0 then normal = integer(-15)
    elseif compare(normal, integer(15)) > 0 then normal = integer(15) end
    return truncate(mul(integer(base), div(add(normal, integer(100)), integer(100))))
end

local function start(secret, nominal, locked)
    local threshold = nominal == -1 and -1 or variance(nominal)
    host.publish(nominal, threshold, 0, locked, string.rep("x", #secret), "active", 0)
    return nil
end

local function target(secret, difficulty, security, locked)
    local modifier = modifiers[security]
    if modifier == nil then error("Unsupported native security level") end
    return start(secret, truncate(mul(integer(difficulty), number(modifier))), locked)
end

local function password(secret, difficulty, locked)
    return start(secret, difficulty, locked)
end

local function advance(secret, nominal, threshold, counter, locked, guess, work, visible, target_alive)
    if not visible or #secret == 0 or work == 0 then
        host.publish(nominal, threshold, counter, locked, guess, "idle", 0)
        return nil
    end
    local events = 0
    for _ = 1, work do
        if not target_alive then
            host.publish(nominal, threshold, counter, locked, guess, "retired", events)
            return nil
        end
        if locked >= #secret then
            host.publish(nominal, threshold, counter, locked, guess, "complete", events)
            return nil
        end
        counter = counter == 2147483647 and -2147483648 or counter + 1
        if threshold ~= -1 and counter >= threshold then
            guess = guess:sub(1, locked) .. secret:sub(locked + 1, locked + 1) .. guess:sub(locked + 2)
            locked, events = locked + 1, events + 1
            threshold, counter = variance(nominal), 0
        end
        local bytes = {guess:sub(1, locked)}
        for i = locked + 1, #secret do
            local letter = (host.random31() * 26) // 2147483648 + 1
            bytes[#bytes + 1] = alphabet:sub(letter, letter)
        end
        guess = table.concat(bytes)
    end
    host.publish(nominal, threshold, counter, locked, guess, "active", events)
    return nil
end
return {target=target, password=password, advance=advance}
