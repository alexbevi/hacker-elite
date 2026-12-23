-- SPDX-License-Identifier: GPL-3.0-or-later
local dialog = (...).gateway_dialog

return dialog.acknowledgement {
    page = "login",
    title = "title",
    subtitle = "login.subtitle",
    message = "login.body",
    x = 170, width = 270,
    id = "okbutton 0 0 ",
    command = "open",
    target = "gateway.links",
}
