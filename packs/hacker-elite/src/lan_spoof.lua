-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    required = function() return 70 end,
    succeeds = function(version, difficulty) return version >= difficulty end
}
