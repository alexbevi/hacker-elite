-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(page, action, running)
    if action == "ok" or (action == "return" and running) then
        host.command("open", "gateway.links")
    end
    return page
end

local function new(page, compose)
    return {
        open = function() return page end,
        compose = compose,
        handle = handle,
    }
end

return { new = new }
