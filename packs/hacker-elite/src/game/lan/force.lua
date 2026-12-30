-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    required = function() return 100 end,
    advance = function(required, completed, units)
        return math.min(required, completed + units)
    end,
    succeeds = function() return true end
}
