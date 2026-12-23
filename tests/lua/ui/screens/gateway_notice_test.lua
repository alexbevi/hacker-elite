-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("failure", "hacker-elite:connection-failure", "")
    host.test("disconnected", "hacker-elite:disconnected", "")
    return nil
end

local function dismiss()
    local page = host.open()
    for _, running in ipairs({true, false}) do
        assert(host.handle(page, "ok", running) == page)
        assert(host.command() == "open" and host.argument() == "gateway.links")
        assert(host.handle(page, "return", running) == page)
        if running then
            assert(host.command() == "open" and host.argument() == "gateway.links")
        else
            assert(host.command() == "")
        end
        assert(host.handle(page, "escape", running) == page and host.command() == "")
    end
    return nil
end

return { cases = cases, disconnected = dismiss, failure = dismiss }
