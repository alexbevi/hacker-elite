-- SPDX-License-Identifier: GPL-3.0-or-later

local toolbar = (...).toolbar_panes

local function handle(kind, _)
    return toolbar.is_form_id(kind) and kind or ""
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
