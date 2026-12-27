-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    required = function(size) return size * 90 end,
    advance = function(required, completed, units, version, encrypted)
        if units == 0 then host.publish(completed, "progress"); return nil end
        local increment = version > encrypted and math.floor(version - encrypted) or 1
        local spent = units
        if increment > 0 then
            spent = math.min(units, math.max(1, (required - completed + increment - 1) // increment))
        end
        -- Native work stops on the crossing unit and retains its overshoot.
        local next = completed + spent * increment
        local outcome = "progress"
        if next >= required then outcome = version >= encrypted and "decrypted" or "failed" end
        host.publish(next, outcome)
        return nil
    end,
}
