-- SPDX-License-Identifier: GPL-3.0-or-later
local dialog = (...).gateway_dialog

return dialog.acknowledgement {
    page = "started",
    title = "blank",
    subtitle = "blank",
    message = "started",
    x = 100, width = 340,
    id = "okbutton 7 0 ",
    command = "dialog",
    target = "gateway.setup",
}
