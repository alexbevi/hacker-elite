-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page)
    host.box("title", 40, 60, 320, 25, "hacker-elite:links.title", "", "linksscreen_maintitle")
    host.rows(50000, 15, 10, 110, "display-contains", true, true, 63, "hacker-elite:links.expired")
    return page
end

return { open = function() return "invalid" end, handle = function() return "" end, compose = compose }
