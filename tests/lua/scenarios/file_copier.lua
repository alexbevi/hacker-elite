-- SPDX-License-Identifier: GPL-3.0-or-later
local function replacement()
    local title = "filecopier_title 1"
    local border = "filecopier_border 1"
    local progress = "filecopier_progress 1"
    local close = "filecopier_close 1"

    assert(host.bounds(title, "x") == 245 and host.bounds(title, "y") == 420)
    assert(host.bounds(progress, "w") == 90 and host.caption(progress) == "Select source")
    assert(not host.selected())
    host.mouse(border, false)
    assert(not host.selected())
    host.mouse(title, false)
    host.bind_source()

    host.tick(100)
    host.tick(1)
    assert(host.caption(progress) == "Downloading..." and host.bounds(progress, "w") == 90)
    host.tick(1000)
    assert(host.bounds(title, "x") == 15 and host.bounds(title, "y") == 140)
    assert(host.bounds(progress, "x") == 45 and host.bounds(progress, "y") == 142)
    assert(host.bounds(close, "x") == 150 and host.bounds(close, "y") == 141)

    host.complete_download()
    assert(host.bounds(progress, "w") == 90)
    host.tick(1000)
    assert(host.caption(progress) == "Select memory slot")
    host.store()
    host.tick(1000)
    host.tick(1000)
    assert(host.caption(progress) == "Select source" and host.bounds(progress, "w") == 90)

    host.mouse(close, false)
    assert(not host.exists(title) and not host.exists(progress) and not host.exists(close))
    assert(host.diagnostic() == "")
    return nil
end

return {replacement = replacement}
