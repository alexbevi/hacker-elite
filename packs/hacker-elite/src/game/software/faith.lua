-- SPDX-License-Identifier: GPL-3.0-or-later

return {
    tick = function(version, revelation_version)
        if revelation_version == 0 then return "absent" end
        if version < revelation_version then return "wait" end
        return "purge"
    end,
}
