-- SPDX-License-Identifier: GPL-3.0-or-later
-- Evaluation/store order follows docs/evidence/task-arithmetic.md.
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local negate, compare, store = host.ext_neg, host.ext_compare, host.ext_store

local function change(priorities, index, delta, redistribute)
    local zero, one = integer(0), integer(1)
    local old = number(priorities[index])
    local sum = add(old, number(delta))
    local actual = delta
    if compare(sum, one) > 0 then
        actual = store(sub(one, old))
        priorities[index] = 1.0
    elseif compare(sum, zero) < 0 then
        actual = store(sub(zero, old))
        priorities[index] = 0.0
    else
        priorities[index] = store(sum)
    end
    if redistribute then
        for i = 1, #priorities do
            if i ~= index then
                local product = mul(number(actual), number(priorities[i]))
                local ratio = div(integer(#priorities), integer(#priorities - 1))
                change(priorities, i, store(mul(negate(ratio), product)), false)
            end
        end
    end
end
local function compensate(priorities)
    local total = 0.0
    for i = 1, #priorities do total = store(add(number(total), number(priorities[i]))) end
    local deficit = store(sub(integer(1), number(total)))
    if compare(number(deficit), number(0.05)) > 0 then
        for i = 1, #priorities do
            change(priorities, i, store(mul(number(deficit), number(priorities[i]))), false)
        end
    end
end
local function allocate(event, count, index, removed)
    local priorities = {}
    for i = 1, count do priorities[i] = host.priority(i) end
    if event == "add" then
        local share = store(div(integer(1), integer(count)))
        for i = 1, count - 1 do
            change(priorities, i, store(mul(negate(number(share)), number(priorities[i]))), false)
        end
        change(priorities, count, share, false)
    elseif event == "remove" then
        if count > 0 then
            local ratio = store(div(integer(count + 1), integer(count)))
            for i = 1, count do
                local product = mul(number(removed), number(priorities[i]))
                change(priorities, i, store(mul(product, number(ratio))), false)
            end
        end
    elseif event == "increase" or event == "decrease" then
        change(priorities, index, event == "increase" and 0.2 or -0.2, true)
    else
        error("Unknown CPU allocation event")
    end
    if count > 0 then compensate(priorities) end
    for i = 1, count do host.publish_priority(i, priorities[i]) end
    return nil
end
local function work(budget, priority, accumulator)
    local total = add(mul(integer(budget), number(priority)), number(accumulator))
    local accumulated = store(total)
    local units, remainder = 0, accumulated
    if compare(total, integer(1)) > 0 then
        units = host.ext_truncate(sub(total, integer(1))) + 1
        remainder = store(sub(number(accumulated), integer(units)))
    end
    host.publish_work(accumulated, units, remainder)
    return nil
end
local function cycle(cpu_speed, elapsed, game_speed)
    local due = game_speed > 0 and elapsed >= 100
    host.publish_cycle(due, due and cpu_speed // 10 or 0)
    return nil
end
return {allocate=allocate, work=work, cycle=cycle}
