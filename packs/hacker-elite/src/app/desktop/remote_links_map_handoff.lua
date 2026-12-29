-- SPDX-License-Identifier: GPL-3.0-or-later

local function collapse()
    return "collapse"
end

local function empty()
    return ""
end

return {open = empty, compose = empty, handle = collapse}
