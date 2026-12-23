-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page)
    host.box("title", 40, 60, 320, 25, "links.title", "")
    host.rows(50000, 15, 10, 110, "display-contains")
    return page
end

return { open = function() return "invalid" end, handle = function() return "" end, compose = compose }
