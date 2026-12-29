-- SPDX-License-Identifier: GPL-3.0-or-later

local toolbar = (...).toolbar_panes

local function handle(name, _)
    return toolbar.is_form_id(name) and name or ""
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
