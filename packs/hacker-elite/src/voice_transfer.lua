-- SPDX-License-Identifier: GPL-3.0-or-later
-- Numeric stores and positive-unit completion: docs/evidence/voice-analyser.md.
local integer, number = host.ext_integer, host.ext_number
local function required(size, modem, limit)
    local stored = host.ext_store_float(integer(size))
    local ratio = host.ext_div(number(stored), integer(math.min(modem, limit)))
    return host.ext_truncate(host.ext_mul(ratio, integer(45)))
end
local function advance(required, completed, units)
    if units == 0 then return completed end
    return math.min(math.max(1, required), completed + units)
end
return {required=required, advance=advance}
