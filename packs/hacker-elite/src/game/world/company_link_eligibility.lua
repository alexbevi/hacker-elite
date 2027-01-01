-- SPDX-License-Identifier: GPL-3.0-or-later

local function ascii_lower(byte)
    if byte >= 65 and byte <= 90 then return byte + 32 end
    return byte
end

local function matches(company, name)
    if #name < #company then return false end
    for offset = 1, #company do
        if ascii_lower(company:byte(offset)) ~= ascii_lower(name:byte(offset)) then return false end
    end
    return true
end

return { matches = matches }
