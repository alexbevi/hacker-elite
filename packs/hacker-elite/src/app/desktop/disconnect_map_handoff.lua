-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(source)
    return source == "manual" and "keep" or "collapse"
end

local function empty()
    return ""
end

return {open = empty, compose = empty, handle = handle}
