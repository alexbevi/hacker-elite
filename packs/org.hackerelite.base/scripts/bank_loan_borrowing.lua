-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    available = function(cash, principal)
        return principal >= 0 and math.max(0, 3000 - principal) or 0
    end
}
