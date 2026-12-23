-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    target = function(kind, device, level, version)
        if kind ~= device then return 0 end
        if level > version then return 1 end
        return 2
    end,
}
