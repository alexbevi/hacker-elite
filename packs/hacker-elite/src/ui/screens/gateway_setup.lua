-- SPDX-License-Identifier: GPL-3.0-or-later
local dialog = (...).gateway_dialog

return dialog.new {
    page = "setup",
    title = "title",
    subtitle = "setup.subtitle",
    body = {
        id = "caption 0 0", key = "setup.body", style = "body",
        x = 50, y = 120, width = 400, height = 280,
    },
    choices = {
        {
            id = "runtutorial 43 0 ", label = "yes", tooltip = "tutorial.tooltip", x = 300,
            action = "yes", command = "tutorial", target = "gateway.links",
        },
        {
            id = "dontruntutorial 0 0 ", label = "no", tooltip = "skip.tooltip", x = 200,
            action = "no", command = "open", target = "gateway.links",
        },
    },
}
