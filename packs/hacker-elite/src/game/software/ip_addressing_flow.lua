-- SPDX-License-Identifier: GPL-3.0-or-later

local Flow = {}
local unset = -1
local lookup_cooldown = 5

function Flow.go(phase, result_second, wake_second, delay)
    if phase == "input" then
        local deadline = delay == unset and unset or host.seconds() + delay
        host.transition("pending", result_second, deadline)
    else
        host.transition("input", result_second, wake_second)
    end
    return nil
end

function Flow.poll(phase, result_second, wake_second, cooldown)
    if phase == "pending" then
        if wake_second == unset or host.seconds() >= wake_second then
            return "resolve"
        end
    elseif phase == "result" then
        local lifetime = cooldown == unset and lookup_cooldown or cooldown
        if host.seconds() - result_second > lifetime then
            return "clear"
        end
    end
    return "wait"
end

function Flow.complete(action, result_second, wake_second)
    if action == "resolve" then
        host.transition("result", host.seconds(), wake_second)
    else
        host.transition("input", result_second, wake_second)
    end
    return nil
end

return Flow
