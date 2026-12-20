-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    required = function(capacity)
        return 3 * capacity
    end,
    scan = function(capacity, completed, required)
        return (capacity * completed + required // 2) // required
    end
}
