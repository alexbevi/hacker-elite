-- SPDX-License-Identifier: GPL-3.0-or-later

local name_tree = (...).name_tree

local function ascii_lower(text)
    local bytes = {text:byte(1, #text)}
    for index, byte in ipairs(bytes) do
        if byte >= 65 and byte <= 90 then bytes[index] = byte + 32 end
    end
    return string.char(table.unpack(bytes))
end

local function contains(text, needle)
    for first = 1, #text - #needle + 1 do
        if text:sub(first, first + #needle - 1) == needle then return true end
    end
    return false
end

local function select_quotes(count, first_type, last_type, filter)
    local needle = ascii_lower(filter)
    name_tree.visit(count, host.name_compare, function(index)
        local kind = host.company_type(index)
        if kind >= first_type and kind <= last_type and
            (needle == "" or contains(ascii_lower(host.name(index)), needle)) then
            host.include(index)
        end
    end)
    return nil
end

return {select = select_quotes}
