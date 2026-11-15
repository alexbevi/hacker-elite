-- SPDX-License-Identifier: GPL-3.0-or-later
local function lower(value)
    local bytes = {}
    for i = 1, #value do
        local b = string.byte(value, i)
        if b >= 65 and b <= 90 then b = b + 32 end
        bytes[i] = string.char(b)
    end
    return table.concat(bytes)
end
local function safe_name(value)
    local bytes = {}
    for i = 1, #value do
        local c = string.sub(value, i, i)
        bytes[i] = c == ";" and "." or c
    end
    return table.concat(bytes)
end
return {
    evaluate = function(recipient, body, contact, description, record, field, first, second)
        if recipient ~= contact or not host.contains(body, description) then return "unmatched" end
        if not host.computer_known() then return "unsupported" end
        record = safe_name(record)
        if not host.record_exists(record) then return "unsupported" end
        if not host.field_present(record) then return "unchanged" end
        local value = lower(host.field_value(record))
        if host.contains(value, lower(first)) and host.contains(value, lower(second)) then return "completed" end
        return "unchanged"
    end,
}
