-- SPDX-License-Identifier: GPL-3.0-or-later

local toolbar = (...).toolbar_panes

local function handle(name, _)
    if toolbar.is_form_id(name) then return name end
    local pane = toolbar.find(name)
    if not pane or pane.destination then return "" end
    return pane.operation or "pane." .. pane.name
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
