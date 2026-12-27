-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    required = function(size)
        return size * 9
    end,
    advance = function(required, completed, units)
        if units == 0 then host.publish(completed, false); return nil end
        local next = math.min(math.max(1, required), completed + units)
        host.publish(next, next >= required)
        return nil
    end
}
