-- SPDX-License-Identifier: GPL-3.0-or-later

local toolbar = (...).toolbar_panes

local function handle(name, _)
    local pane = toolbar.find(name)
    if not pane then return "" end
    return pane.operation or "pane." .. pane.name
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
