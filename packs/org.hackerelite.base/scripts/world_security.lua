-- SPDX-License-Identifier: GPL-3.0-or-later
-- Native schedule and numeric stores: docs/evidence/connection-tracing.md.
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local compare, truncate = host.ext_compare, host.ext_truncate

local function idle(now, next_update)
    if now > next_update then return now + 2 end
    return next_update
end

local function describe(address, bank)
    if host.has_computer() then
        host.computer(host.computer_type(), host.trace_speed(), host.trace_action())
        for i = 0, host.system_count() - 1 do
            host.system(host.system_type(i), host.system_level(i), host.system_enabled(i), host.system_bypassed(i))
        end
    elseif host.initialized_known() then host.unavailable()
    elseif address == "128.185.0.4" then
        host.computer(0, 30, 1)
        host.system(4, 1, true, false)
    elseif address == "128.185.0.8" then
        host.computer(0, 5, 9)
        for _, kind in ipairs({1, 2, 4}) do host.system(kind, 5, true, false) end
    elseif address == "458.615.48.651" then host.computer(0, 15, 3)
    elseif address == "234.773.0.666" then host.computer(0, -1, 0)
    elseif bank ~= "" and address == bank then
        host.computer(8, 5, 9)
        for _, kind in ipairs({1, 4}) do host.system(kind, 5, true, false) end
    else host.unavailable() end
    return nil
end

local function delay(account)
    local value, kind = host.trace_speed(), host.computer_type()
    if account == -1 then
        if host.trace_action() >= 5 then value = truncate(mul(integer(value), number(0.1))) end
    else
        if account ~= 1 then value = truncate(mul(integer(value), number(0.7))) end
        if kind == 4 then value = value * 4 end
        if account == 1 and kind == 8 then value = truncate(mul(integer(value), number(1.6))) end
    end
    if value < -2147483648 or value > 2147483647 then error("Trace delay exceeds signed-32 range") end
    return math.max(2, value)
end

local function variance(base)
    local sum, last = 0.0
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), number(0x1p-31)), number(sum))
        sum = host.ext_store_float(last)
    end
    local normal = add(mul(div(integer(10), integer(3)), sub(last, integer(6))), integer(0))
    if compare(normal, integer(-10)) < 0 then normal = integer(-10)
    elseif compare(normal, integer(10)) > 0 then normal = integer(10) end
    return truncate(mul(integer(base), div(add(normal, integer(100)), integer(100))))
end

local function running_system(kind, count)
    for i = 0, count - 1 do
        if host.system_type(i) == kind and host.system_enabled(i) and not host.system_bypassed(i) then return true end
    end
    return false
end

local function evaluate(event, now, name, active, cursor, deadline, monitor, index, scan_due, flagged, next_update)
    local count, size, caught = host.system_count(), host.route_size(), false
    local function begin_trace()
        if not active and host.trace_action() > 0 then active, cursor = true, 0 end
    end
    if event == "connect" then
        active, cursor, deadline = false, 0, now
        monitor, index, flagged, scan_due = 0, 0, -1, 0
        if count > 0 then monitor, scan_due = 1, now + 30 // count end
        for i = 0, count - 1 do
            if not host.system_enabled(i) then begin_trace(); break end
        end
    elseif event == "trace-request" then begin_trace()
    elseif event == "systems-changed" then
        -- Flag publication preserves trace/monitor progress until its next update.
    elseif event == "password-target" or event == "log-target" then
        if running_system(4, count) then begin_trace() end
    elseif event == "login" then
        if name == "admin" then begin_trace() end
    elseif event == "end-trace" then active = false
    elseif event == "disconnect" then active, cursor, monitor, flagged = false, 0, 0, -1
    elseif event == "update" then
        if now > next_update then
            if monitor == 1 and now > scan_due then
                if running_system(4, count) then
                    flagged, monitor, scan_due = index, 2, now + 4
                else scan_due = now + (count == 0 and 30 or 30 // count) end
            elseif monitor == 2 and now > scan_due then
                if running_system(4, count) and (host.system_bypassed(flagged) or not host.system_enabled(flagged)) then begin_trace() end
                index, flagged, monitor = (index + 1) % count, -1, 1
                scan_due = now + 30 // count
            end
            if host.trace_speed() >= 0 and active then
                if cursor < size - 1 and now > deadline then
                    cursor = cursor + 1
                    deadline = now + variance(delay(host.account(size - cursor - 1)))
                end
                caught = cursor == size - 1
            end
            next_update = idle(now, next_update)
        end
    else error("Unknown security event") end
    local remaining = 0
    if active then
        for i = size - cursor - 1, 0, -1 do remaining = remaining + delay(host.account(i)) end
    end
    host.publish(active, cursor, deadline, monitor, index, scan_due, flagged, next_update, caught, remaining)
    return nil
end
local function caught_counts(recent, current, previous)
    return ((recent + 1 + 0x80000000) & 0xffffffff) - 0x80000000,
        ((current + 1 + 0x80000000) & 0xffffffff) - 0x80000000, previous
end
local function caught_immediate(action, size, recent, current, previous)
    host.counters(caught_counts(recent, current, previous))
    if action >= 4 then
        if host.has_criminal_record() then
            local old = ""
            if host.convictions_known() then
                local value = host.convictions()
                local none = false
                for i = 1, #value - 3 do
                    if string.sub(value, i, i + 3) == "None" then none = true; break end
                end
                if not none then old = value .. "\n" end
            end
            host.set_convictions(old .. "Unauthorised systems access\n")
        end
        local penalty = (size < 0 and -((-size) // 10) or size // 10) + 1
        host.change_rating("uplink", -penalty)
        host.change_rating("neuromancer", -penalty)
    end
    return nil
end
local function caught(action, recent, current, previous)
    if action == 0 or action == 1 then
        local r, c, p = caught_counts(recent, current, previous)
        host.caught(r, c, p, action == 1 and "disconnect" or "none")
    else host.caught(recent, current, previous, "unsupported") end
    return nil
end
local function file_target_allowed()
    return not running_system(2, host.system_count())
end
local function log_target_allowed()
    return not running_system(1, host.system_count())
end
return {describe=describe, evaluate=evaluate, caught=caught, idle=idle, caught_immediate=caught_immediate, admit=function(status) return status == 0 end,
    file_target_allowed=file_target_allowed, log_target_allowed=log_target_allowed}
